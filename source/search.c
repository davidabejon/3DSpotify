#include "search.h"

#include "app.h"
#include "cfg3ds.h"
#include "pathfinder.h"
#include "pf_hash.h"
#include "player.h"
#include "worker.h"

#include <3ds.h>

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static search_job search;
/* Stopping it cancels the search. */
static worker search_task;

/* --- Search ------------------------------------------------------------ */

/* Pathfinder off until the app restarts: its hash could not be mended, or
 * it refused this client (403). Only the search thread touches it, and
 * one search runs at a time. A 429 does not count: that search alone goes
 * the old way. */
static bool pathfinder_off;

#ifdef APP_DEBUG
/* One line per search in search_trace.log, next to the config, for the
 * console checks: where the results came from, why not pathfinder, and
 * what each step took. Never the token, never the query. Debug builds
 * only; the search thread alone writes it, one search at a time. */
static struct {
	char line[256];
	size_t len;
} trace;

static void trace_add(const char *fmt, ...)
	__attribute__((format(printf, 1, 2)));
static void trace_add(const char *fmt, ...)
{
	if (trace.len >= sizeof(trace.line) - 1)
		return;
	va_list ap;
	va_start(ap, fmt);
	int n = vsnprintf(trace.line + trace.len, sizeof(trace.line) - trace.len,
	                  fmt, ap);
	va_end(ap);
	if (n > 0)
		trace.len += (size_t)n;
	if (trace.len > sizeof(trace.line) - 1)
		trace.len = sizeof(trace.line) - 1;
}

static void trace_append(const char *line)
{
	char path[320];
	cfg_dir(path, sizeof(path));
	size_t at = strlen(path);
	snprintf(path + at, sizeof(path) - at, "search_trace.log");
	FILE *f = fopen(path, "a");
	if (!f)
		return;
	fprintf(f, "%s\n", line);
	fclose(f);
}

static void trace_write(void)
{
	trace_append(trace.line);
}

/* One line per artist detail as it turns ready, and one more when its
 * discography arrives, from the main thread: counts, the newest release's
 * date (to check how dates decode) and how long the discography took;
 * never a name or the biography's text. */
void trace_artist(const detail_doc *d)
{
	static const detail_doc *last;
	static unsigned last_serial;
	static bool last_pending;
	static u64 ready_at;
	if (!d || d->kind != DETAIL_ARTIST || d->state != DETAIL_READY ||
	    d->preview)
		return;
	bool fresh = d != last || d->serial != last_serial;
	bool arrived = !fresh && last_pending && !d->loading_more;
	if (!fresh && !arrived)
		return;
	last = d;
	last_serial = d->serial;
	last_pending = d->loading_more;
	if (fresh)
		ready_at = osGetTime();
	char line[128];
	snprintf(line, sizeof(line),
	         "artist: top=%d releases=%d of %d bio=%uB newest=%d%s +%dms",
	         d->track_rows, d->coll_rows, d->release_count,
	         (unsigned)(d->bio ? strlen(d->bio) : 0), d->newest_release,
	         d->loading_more ? " naming..." : "",
	         (int)(osGetTime() - ready_at));
	trace_append(line);
}
#define TRACE(...) trace_add(__VA_ARGS__)
#else
#define TRACE(...) ((void)0)
#endif

/* Names `n` track URIs into job->tracks with one metadata batch. Returns
 * how many, or -1. */
static int search_name_tracks(search_job *job, char uris[][64], int n,
                              char *error, size_t errlen)
{
	const char *uri_ptrs[SEARCH_LIMIT];
	if (n <= 0)
		return 0;
	for (int i = 0; i < n; i++)
		uri_ptrs[i] = uris[i];
	int named = sp_track_metadata_batch(job->host, job->library_token,
	                                    uri_ptrs, n, job->tracks, error,
	                                    errlen);
	secure_clear(uri_ptrs, sizeof(uri_ptrs));
	return named;
}

/* One sp_search_typed, traced. */
static int search_typed_once(search_job *job, sp_typed_search *typed,
                             char *error, size_t errlen)
{
	int rc = sp_search_typed(job->library_token, job->query,
	                         pf_hash_current(), typed,
	                         &search_task.stop, error, errlen);
	TRACE(" top=%d tracks=%d artists=%d albums=%d playlists=%d",
	      typed->ms[0], typed->ms[1 + RESULT_TRACKS],
	      typed->ms[1 + RESULT_ARTISTS], typed->ms[1 + RESULT_ALBUMS],
	      typed->ms[1 + RESULT_PLAYLISTS]);
	return rc;
}

/* Every kind through pathfinder, the tracks then named for their files.
 * Mends a stale hash once. Returns 0, PF_CANCELLED or -1. */
static int search_pathfinder(search_job *job, char uris[][64], char *error,
                             size_t errlen)
{
	sp_typed_search typed = {
		.items = { job->tracks, job->artists, job->albums, job->playlists },
		.max = { SEARCH_LIMIT, SEARCH_ITEMS_MAX, SEARCH_ITEMS_MAX,
		         SEARCH_ITEMS_MAX },
	};
	TRACE("pathfinder");
	int rc = search_typed_once(job, &typed, error, errlen);
	if (rc == PF_STALE_HASH && !search_task.stop) {
		u64 t0 = osGetTime();
		bool mended = pf_hash_refresh(error, errlen) == 0;
		TRACE(" hash=%s:%d", mended ? "mended" : "FAILED",
		      (int)(osGetTime() - t0));
		(void)t0;
		if (mended)
			rc = search_typed_once(job, &typed, error, errlen);
		/* No new hash, or the new one is stale too: not again this
		 * run. */
		if (rc == PF_STALE_HASH)
			pathfinder_off = true;
	}
	if (rc == PF_STALE_HASH)
		rc = -1;
	if (rc == -1) {
		if (typed.status)
			TRACE(" FAILED HTTP %d", typed.status);
		else
			TRACE(" FAILED %s", error);
		if (typed.status == 403)
			pathfinder_off = true;
	}
	if (rc != 0)
		return rc;

	/* The tracks come by URI only: the batch names them and brings the
	 * files to play. */
	int n = typed.count[RESULT_TRACKS];
	for (int i = 0; i < n; i++)
		snprintf(uris[i], 64, "%s", job->tracks[i].uri);
	u64 t0 = osGetTime();
	job->count = search_name_tracks(job, uris, n, error, errlen);
	TRACE(" meta=%d", (int)(osGetTime() - t0));
	(void)t0;
	if (search_task.stop)
		return PF_CANCELLED;
	if (job->count < 0)
		return -1;

	job->kind_count[RESULT_TRACKS] = job->count;
	for (int k = RESULT_ARTISTS; k < RESULT_KINDS; k++)
		job->kind_count[k] = typed.count[k];
	for (int k = 0; k < RESULT_KINDS; k++)
		job->offered[k] = true;
	job->best_kind = -1;
	int best = typed.best_kind;
	if (best >= 0 && best < RESULT_KINDS && job->kind_count[best] > 0) {
		int at = search_find_uri(typed.items[best], job->kind_count[best],
		                         typed.best_uri);
		/* Not among the rows kept: the list is still ours, so its first
		 * one. */
		job->best_kind = best;
		job->best_index = at >= 0 ? at : 0;
	}
	return 0;
}

/* Today's search: tracks from context-resolve, artists and albums made up
 * from them, no playlists. */
static int search_fallback(search_job *job, char uris[][64], char *error,
                           size_t errlen)
{
	int n = sp_search_tracks(job->host, job->library_token, job->query,
	                         uris, SEARCH_LIMIT, error, errlen);
	if (search_task.stop)
		return PF_CANCELLED;
	if (n < 0)
		return -1;
	job->count = search_name_tracks(job, uris, n, error, errlen);
	if (search_task.stop)
		return PF_CANCELLED;
	if (job->count < 0)
		return -1;
	job->kind_count[RESULT_TRACKS] = job->count;
	job->kind_count[RESULT_ARTISTS] =
	    search_derive_artists(job->tracks, job->count, job->artists,
	                          SEARCH_ITEMS_MAX);
	job->kind_count[RESULT_ALBUMS] =
	    search_derive_albums(job->tracks, job->count, job->albums,
	                         SEARCH_ITEMS_MAX);
	job->kind_count[RESULT_PLAYLISTS] = 0;
	job->offered[RESULT_TRACKS] = true;
	job->offered[RESULT_ARTISTS] = true;
	job->offered[RESULT_ALBUMS] = true;
	job->offered[RESULT_PLAYLISTS] = false;
	job->best_kind = -1;
	return 0;
}

static void search_worker(void *arg)
{
	search_job *job = arg;
	char uris[SEARCH_LIMIT][64];
	char error[sizeof(job->error)] = {0};
	int rc = -1;
	bool use_pathfinder = !pathfinder_off;
#ifdef APP_DEBUG
	trace.len = 0;
	trace.line[0] = '\0';
	/* To try the fallback on the console without breaking anything. */
	char forced[8];
	if (cfg_get("pf_force_fallback", forced, sizeof(forced)) &&
	    strcmp(forced, "1") == 0)
		use_pathfinder = false;
#endif
	u64 start = osGetTime();

	if (use_pathfinder)
		rc = search_pathfinder(job, uris, error, sizeof(error));
	else
		TRACE("pathfinder %s", pathfinder_off ? "off" : "forced off");

	/* Anything but a cancel goes the old way, without a word: a search
	 * fails only when that fails too. */
	if (rc != 0 && rc != PF_CANCELLED && !search_task.stop) {
		memset(job->kind_count, 0, sizeof(job->kind_count));
		job->count = 0;
		error[0] = '\0';
		u64 t0 = osGetTime();
		rc = search_fallback(job, uris, error, sizeof(error));
		TRACE(" | fallback=%d%s", (int)(osGetTime() - t0),
		      rc == 0 ? "" : " FAILED");
		(void)t0;
	}
	TRACE(" | total=%d", (int)(osGetTime() - start));
	(void)start;

	if (search_task.stop || rc == PF_CANCELLED) {
		job->result = -2;
	} else if (rc != 0) {
		snprintf(job->error, sizeof(job->error), "%s",
		         error[0] ? error : tr(STR_ERR_SEARCH_LOAD));
		job->result = -1;
	} else {
		job->result = 0;
	}
#ifdef APP_DEBUG
	if (job->result != -2)
		trace_write();
#endif
	secure_clear(uris, sizeof(uris));
	secure_clear(error, sizeof(error));
}

/* What to suggest for a failed search, from the HTTP status in `error`. */
static str_id search_error_advice(const char *error)
{
	if (strstr(error, "HTTP 401"))
		return STR_SEARCH_HTTP_401;
	if (strstr(error, "HTTP 403"))
		return STR_SEARCH_HTTP_403;
	if (strstr(error, "HTTP 429"))
		return STR_SEARCH_HTTP_429;
	return STR_SEARCH_CHECK_WIFI;
}

static void search_join(void)
{
	worker_join(&search_task);
	secure_clear(search.library_token, sizeof(search.library_token));
	secure_clear(search.host, sizeof(search.host));
}

/* Cancels a running search and waits for its request in flight. The
 * wait blocks the decoder, so the track pauses meanwhile instead of
 * running dry. */
void search_stop(void)
{
	if (!worker_running(&search_task))
		return;
	worker_abort(&search_task);
	view_results_cancelling();
	bool held = player_held();
	player_hold(true);
	search_join();
	player_hold(held);
	view_results_idle();
}

/* Starts searching `query` in the background: the Search tab shows it
 * running, and the main loop, the audio included, goes on meanwhile. */
void search_start(const spotify_session *session, const char *query)
{
	search_stop();
	memset(&search, 0, sizeof(search));
	snprintf(search.query, sizeof(search.query), "%s", query);
	recent_remember(search.query);
	snprintf(search.host, sizeof(search.host), "%s", session->host);
	snprintf(search.library_token, sizeof(search.library_token), "%s",
	         session->library_token);
	/* Its details came from the results being replaced. */
	details_clear(TAB_SEARCH);
	view_results_searching();
	if (!worker_start(&search_task, search_worker, &search, 16 * 1024)) {
		snprintf(search.error, sizeof(search.error), "%s",
		         tr(STR_ERR_SEARCH_THREAD));
		secure_clear(search.library_token, sizeof(search.library_token));
		view_results_error(search_error_advice(search.error));
	}
}

/* Once per frame: shows a finished search. */
void search_poll(void)
{
	if (!worker_finished(&search_task))
		return;
	search_join();
	if (search_task.stop) {
		view_results_idle();
		/* Cancelled from its tab: back home, as before the tabs. */
		if (active_tab == TAB_SEARCH)
			switch_tab(TAB_HOME);
	} else if (!net_online) {
		/* The connection went while it searched. */
		view_results_error(STR_OFFLINE_SEARCH);
	} else if (search.result == 0) {
		results_content found = {
			.items = { search.tracks, search.artists, search.albums,
			           search.playlists },
			.preferred_kind = search.best_kind,
			.preferred_index = search.best_index,
		};
		for (int k = 0; k < RESULT_KINDS; k++) {
			found.count[k] = search.kind_count[k];
			found.offered[k] = search.offered[k];
		}
		view_results_show(&found);
	} else {
		view_results_error(search_error_advice(search.error));
	}
}

bool search_running(void)
{
	return worker_running(&search_task);
}

bool search_cancel(void)
{
	if (!worker_running(&search_task) || search_task.stop)
		return false;
	worker_abort(&search_task);
	return true;
}

const search_job *search_found(void)
{
	return &search;
}

void search_forget(void)
{
	secure_clear(&search, sizeof(search));
}
