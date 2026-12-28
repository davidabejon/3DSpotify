#include "details.h"

#include "artist_logic.h"
#include "autosync_logic.h"
#include "detail_logic.h"
#include "downloads.h"
#include "http3ds.h"
#include "list_logic.h"
#include "lang.h"
#include "meta_parse.h"
#include "worker_priority.h"

#include <3ds.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* An http_session, a TLS handshake and a metadata batch: what the
 * thumbnails' worker needs too. */
#define DETAIL_WORKER_STACK (32 * 1024)
/* The most tracks one load names: a playlist page (SP_PLAYLIST_PAGE) or a
 * whole album or artist (DETAIL_MAX_TRACKS). */
#define DETAIL_JOB_MAX (SP_PLAYLIST_PAGE > DETAIL_MAX_TRACKS \
                        ? SP_PLAYLIST_PAGE : DETAIL_MAX_TRACKS)
/* After a playlist page failed, the next try waits this long, so a list
 * resting at its end does not ask again every frame. */
#define DETAIL_MORE_RETRY_MS 5000

/* One load at a time. Everything the worker touches is here, so a load
 * that nobody wants any more can finish on its own without harm. Global,
 * never on a thread's stack: the tracks alone are ~23 KB. */
typedef struct {
	detail_kind kind;
	/* A further page of a playlist or album already shown, from item `from`;
	 * the first load is a page from 0 that also brings the header. */
	bool page;
	int  from;
	char uri[SP_URI_MAX];
	char host[128];
	char token[1024];
	char username[128];
	int  doc;                     /* the document it is for... */
	unsigned serial;              /* ...as long as it still has this serial */
	sp_album  album;
	sp_artist artist;
	sp_playlist_info playlist;
	const char *uris[DETAIL_JOB_MAX];
	sp_track tracks[DETAIL_JOB_MAX];
	int  count;
	/* An artist's releases were named (and sorted) by this load. */
	bool releases_named;
	long listeners;               /* an artist's; -1 when unknown */
	/* Not a document's load but a sync check (details_sync): the
	 * playlist's track list as gids, for no document in particular. */
	bool check;
	bool sweep;                   /* ...for the sweep on start, not a level */
	uint8_t gids[DETAIL_PLAYLIST_MAX][16];
	int  gid_count;
	uint64_t started;
	int  result;                  /* 0 or -1 */
	char error[192];
	volatile bool cancel_requested;
	volatile bool done;
} detail_job;

/* A downloaded playlist's check, one per stack: the list the service has
 * now, and how it differs from the download. `slot` and `serial` are the
 * opening it was made for, so the same level does not ask again. Global,
 * never on a thread's stack. */
typedef struct {
	char       uri[SP_URI_MAX];
	sync_state state;
	int        slot;
	unsigned   serial;
	uint8_t    gids[DETAIL_PLAYLIST_MAX][16];
	int        count;
	uint64_t   checked_at;
	unsigned   dl_generation;     /* the diff is made again when it moves */
	sync_diff  diff;
} sync_entry;

static detail_doc docs[DETAIL_POOL];
/* Liked Songs: the whole list of URIs, newest first, as its first load
 * read it. Pages after it name the next ones from here, with no request
 * for the list again. Written and read by the worker only (one runs at a
 * time); a new first load replaces it. */
static char liked_uris[DETAIL_PLAYLIST_MAX][SP_URI_MAX];
static int liked_count, liked_total;
/* The same list as gids, copied by the main thread when a first load of
 * Liked Songs is reaped (its check needs no request of its own then), and
 * when. */
static uint8_t liked_gids[DETAIL_PLAYLIST_MAX][16];
static int liked_gid_count;
static uint64_t liked_read_at;
static detail_stack stacks[DETAIL_STACKS];
static detail_job job;
static Thread worker;
static sync_entry syncs[DETAIL_STACKS];

/* The sweep of every downloaded playlist on start (details_autosync_start):
 * the playlists of the index, taken once it has loaded, checked one at a
 * time, and the last check that wants a sync until main.c applies it. */
static struct {
	bool armed;
	bool listed;
	char uris[DL_COLLS_MAX][SP_URI_MAX];
	int  count, next;
	bool ready;                   /* `uri`'s list waits in `gids` */
	char uri[SP_URI_MAX];
	uint8_t gids[DETAIL_PLAYLIST_MAX][16];
	int  gid_count;
	int  synced;                  /* how many wanted a sync */
} sweep;

static void secure_clear(void *data, size_t len)
{
	volatile unsigned char *p = data;
	while (len--)
		*p++ = 0;
}

static detail_stack *stack_of(app_tab tab)
{
	int i = detail_tab_stack(tab);
	return i < 0 ? NULL : &stacks[i];
}

static bool on_top(int slot)
{
	for (int i = 0; i < DETAIL_STACKS; i++)
		if (detail_stack_top(&stacks[i]) == slot)
			return true;
	return false;
}

/* A level going away: its load, if running, is not wanted. */
static void forget_load(int slot)
{
	if (worker && job.doc == slot)
		job.cancel_requested = true;
}

/* --------------------------------------------------------------- worker */

/* job.artist's releases, which the artist's metadata names by gid alone:
 * album batches of SP_ALBUM_BATCH on the open link, then the unnamed
 * dropped (a batch that failed costs its releases, not the detail) and
 * the rest put newest first. Every batch is needed before any row shows:
 * mixing albums and singles by date, the newest may be in the last. */
static void name_releases(http_session *sess)
{
	sp_artist *a = &job.artist;
	int n = a->release_count;
	int batches = artist_batches(n, SP_ALBUM_BATCH);
	for (int b = 0; b < batches && !job.cancel_requested; b++) {
		int from = b * SP_ALBUM_BATCH;
		int len = artist_batch_len(n, SP_ALBUM_BATCH, b);
		const char *uris[SP_ALBUM_BATCH];
		for (int i = 0; i < len; i++)
			uris[i] = a->releases[from + i].uri;
		char err[160];
		sp_album_metadata_batch_s(sess, job.token, uris, len,
		                          &a->releases[from], err, sizeof(err));
	}
	a->release_count = artist_keep_named(a->releases, n);
	sp_sort_releases(a->releases, a->release_count);
	job.releases_named = true;
}

/* A sync check: the playlist's track list, as gids. Liked Songs comes as
 * URIs in a buffer of its own, not liked_uris: a Liked Songs open in a
 * detail pages from that one. */
static int check_list(http_session *sess)
{
	if (strcmp(job.uri, SP_LIKED_URI) != 0)
		return sp_playlist_gids_s(sess, job.token, job.uri,
		                          DETAIL_PLAYLIST_MAX, job.gids,
		                          &job.gid_count, NULL, job.error,
		                          sizeof(job.error));
	char (*uris)[SP_URI_MAX] = malloc(DETAIL_PLAYLIST_MAX * SP_URI_MAX);
	if (!uris)
		return -1;   /* without the memory, no check: it says "failed" */
	int n = sp_liked_s(sess, job.token, job.username, uris,
	                   DETAIL_PLAYLIST_MAX, NULL, job.error,
	                   sizeof(job.error));
	for (int i = 0; i < n; i++)
		if (dl_uri_gid(uris[i], job.gids[job.gid_count]))
			job.gid_count++;
	free(uris);
	return n < 0 ? -1 : 0;
}

static void worker_main(void *arg)
{
	(void)arg;
	int n = 0;
	int rc = -1;
	http_session *sess = http_session_open(job.host);
	if (!sess) {
		snprintf(job.error, sizeof(job.error),
		         tr(STR_ERR_DETAIL_CONNECT_FMT), job.host);
		goto done;
	}
	if (job.check) {
		rc = check_list(sess);
		goto close;
	}
	if (job.kind == DETAIL_ARTIST && job.page) {
		/* The discography of an artist already shown: only names. */
		name_releases(sess);
		rc = 0;
		goto close;
	}
	if (job.kind == DETAIL_ALBUM) {
		/* A further page's URIs came with the job (start). */
		rc = 0;
		if (!job.page)
			rc = sp_album_metadata(sess, job.token, job.uri, &job.album,
			                       job.error, sizeof(job.error));
		n = job.album.track_count;
		if (n > SP_PLAYLIST_PAGE)
			n = SP_PLAYLIST_PAGE;
		for (int i = 0; i < n; i++)
			job.uris[i] = job.album.track_uris[i];
	} else if (job.kind == DETAIL_PLAYLIST &&
	           strcmp(job.uri, SP_LIKED_URI) == 0) {
		/* Liked Songs: the list comes whole, once; a page only names the
		 * next SP_PLAYLIST_PAGE of it. */
		rc = 0;
		memset(&job.playlist, 0, sizeof(job.playlist));
		if (!job.page) {
			int got = sp_liked_s(sess, job.token, job.username, liked_uris,
			                     DETAIL_PLAYLIST_MAX, &liked_total,
			                     job.error, sizeof(job.error));
			liked_count = got < 0 ? 0 : got;
			rc = got < 0 ? -1 : 0;
		}
		int from = job.from < liked_count ? job.from : liked_count;
		n = liked_count - from;
		if (n > SP_PLAYLIST_PAGE)
			n = SP_PLAYLIST_PAGE;
		for (int i = 0; i < n; i++)
			job.uris[i] = liked_uris[from + i];
		job.playlist.items = n;
		job.playlist.total_tracks = liked_total;
	} else if (job.kind == DETAIL_PLAYLIST) {
		/* A page at a time: the service honours the range, so a list of
		 * thousands costs what a short one does. */
		rc = sp_playlist_s(sess, job.token, job.uri, job.from,
		                   SP_PLAYLIST_PAGE, &job.playlist, job.error,
		                   sizeof(job.error));
		n = job.playlist.track_count;
		for (int i = 0; i < n; i++)
			job.uris[i] = job.playlist.track_uris[i];
	} else {
		/* The service already sends the account country's top tracks, so
		 * no country is needed to choose them (probe_meta). */
		rc = sp_artist_metadata(sess, job.token, job.uri, NULL, &job.artist,
		                        job.error, sizeof(job.error));
		n = job.artist.track_count;
		for (int i = 0; i < n; i++)
			job.uris[i] = job.artist.track_uris[i];
	}
	/* Its tracks come as bare ids: one more request, on the same link,
	 * gives them names. */
	if (rc == 0 && n > 0 && !job.cancel_requested) {
		int got = sp_track_metadata_batch_s(sess, job.token, job.uris, n,
		                                    job.tracks, job.error,
		                                    sizeof(job.error));
		if (got < 0)
			rc = -1;
		else
			job.count = got;
	}
	/* An artist's monthly listeners, on the same link (~150 ms): a failure
	 * leaves the number unknown and the detail as it is. */
	if (rc == 0 && job.kind == DETAIL_ARTIST && !job.cancel_requested) {
		char err[160];
		sp_artist_insights_s(sess, job.token, job.uri, &job.listeners, err,
		                     sizeof(err));
	}
	/* An artist with no popular tracks has nothing to show meanwhile: its
	 * discography is named in this load rather than in one of its own. */
	if (rc == 0 && job.kind == DETAIL_ARTIST && job.count == 0 &&
	    !job.cancel_requested)
		name_releases(sess);
close:
	http_session_close(sess);
done:
	job.result = rc;
	__sync_synchronize();
	job.done = true;
}

/* A playlist page onto the end of its document, as much as fits. */
static void append_page(detail_doc *d)
{
	int room = d->capacity - d->count;
	int n = job.count < room ? job.count : room;
	if (n > 0)
		memcpy(d->tracks + d->count, job.tracks,
		       (size_t)n * sizeof(d->tracks[0]));
	d->count += n;
	d->next_from += job.playlist.items;
	d->total_tracks = job.playlist.total_tracks;
	/* An empty page means the end, whatever the total said. */
	d->more = job.playlist.items > 0 && d->next_from < d->total_tracks &&
	          d->count < d->capacity;
}

/* `items` of an album's URIs have been named into `job.tracks`: onto its
 * document. */
static void append_album_page(detail_doc *d, int items)
{
	int room = d->capacity - d->count;
	int n = job.count < room ? job.count : room;
	if (n > 0)
		memcpy(d->tracks + d->count, job.tracks,
		       (size_t)n * sizeof(d->tracks[0]));
	d->count += n;
	d->next_from += items;
	d->more = items > 0 && d->next_from < d->album_uri_count &&
	          d->count < d->capacity;
}

/* An album's first load: its header, its first page, and for a longer one a
 * buffer for every track and the URIs to name the rest from. Without the
 * memory it shows what fits. */
static void apply_album(detail_doc *d)
{
	const sp_album *a = &job.album;
	snprintf(d->title, sizeof(d->title), "%s", a->name);
	snprintf(d->subtitle, sizeof(d->subtitle), "%s", a->artist);
	snprintf(d->art, sizeof(d->art), "%s", a->art_large);
	snprintf(d->art_small, sizeof(d->art_small), "%s", a->art_small);
	snprintf(d->label, sizeof(d->label), "%s", a->label);
	d->year = a->year;
	d->album_type = a->type;
	d->total_tracks = a->total_tracks;

	int total = a->track_count;
	/* Nothing shows the old buffers while the document loads. */
	free(d->owned);
	free(d->album_uris);
	d->owned = NULL;
	d->album_uris = NULL;
	d->tracks = d->inline_tracks;
	d->capacity = DETAIL_MAX_TRACKS;
	if (total > DETAIL_MAX_TRACKS) {
		d->owned = malloc((size_t)total * sizeof(sp_track));
		if (d->owned) {
			d->tracks = d->owned;
			d->capacity = total;
		}
	}
	d->album_uri_count = 0;
	if (total > SP_PLAYLIST_PAGE && d->owned) {
		d->album_uris = malloc((size_t)total * sizeof(d->album_uris[0]));
		if (d->album_uris) {
			memcpy(d->album_uris, a->track_uris,
			       (size_t)total * sizeof(d->album_uris[0]));
			d->album_uri_count = total;
		}
	}
	d->count = 0;
	d->next_from = 0;
	append_album_page(d, total < SP_PLAYLIST_PAGE ? total : SP_PLAYLIST_PAGE);
	d->selected = 0;
	d->first = 0;
	d->state = DETAIL_READY;
}

/* A release as a row's track: what the list, the card and the album's
 * detail need (its artist is this one). */
static void release_as_track(const sp_release *r, const char *artist,
                             sp_track *t)
{
	memset(t, 0, sizeof(*t));
	snprintf(t->uri, sizeof(t->uri), "%s", r->uri);
	snprintf(t->name, sizeof(t->name), "%s", r->name);
	snprintf(t->artist, sizeof(t->artist), "%s", artist);
	snprintf(t->album, sizeof(t->album), "%s", r->name);
	snprintf(t->album_uri, sizeof(t->album_uri), "%s", r->uri);
	snprintf(t->art_small, sizeof(t->art_small), "%s", r->art_small);
	snprintf(t->art_large, sizeof(t->art_large), "%s", r->art_large);
	t->year = r->date / 10000;
}

/* The SP_ALBUM_* each release's row says. */
static void release_types(const sp_release *r, int n, int *types)
{
	for (int i = 0; i < n; i++)
		types[i] = artist_release_type(r[i].type, r[i].group);
}

/* The named releases of job.artist (sorted) as the discography's rows at
 * rows[d->count ...], after what the document lists; the buffer was made
 * with room for them all. */
static void append_releases(detail_doc *d)
{
	static int types[SP_ARTIST_RELEASES_MAX];
	const sp_artist *a = &job.artist;
	release_types(a->releases, a->release_count, types);
	int at = d->count;
	int added = artist_discography_rows(a->release_count, types,
	                                    d->rows + at, d->capacity - at,
	                                    at == 0 && d->bio != NULL);
	for (int i = 0; i < added; i++) {
		const track_row *r = &d->rows[at + i];
		if (r->release)
			release_as_track(&a->releases[r->index], d->title,
			                 &d->tracks[at + i]);
		else
			memset(&d->tracks[at + i], 0, sizeof(d->tracks[0]));
	}
	d->count += added;
	d->coll_rows = added > 0 ? added - 1 : 0;
	d->newest_release = a->release_count > 0 ? a->releases[0].date : 0;
	free(d->releases);
	d->releases = NULL;
}

/* An artist's sections (artist_logic.h) into a buffer made for them all:
 * the popular tracks named by the load, and its discography -- now, when
 * this load named it, else by a load of its own (`loading_more`), whose
 * rows go at the end. False without the memory: the caller lists the
 * tracks alone. */
static bool apply_artist_rows(detail_doc *d)
{
	const sp_artist *a = &job.artist;
	int max = 2 + job.count + a->release_count;
	sp_track *owned = calloc((size_t)max, sizeof(sp_track));
	track_row *rows = malloc((size_t)max * sizeof(track_row));
	/* Waiting for names: the URIs, kept with the document. */
	sp_release *waiting_names = NULL;
	bool later = !job.releases_named && a->release_count > 0;
	if (later)
		waiting_names = malloc((size_t)a->release_count * sizeof(sp_release));
	if (!owned || !rows || (later && !waiting_names)) {
		free(owned);
		free(rows);
		free(waiting_names);
		return false;
	}
	int top_first;
	int n = artist_rows(job.count, 0, NULL, rows, max, &top_first,
	                    d->bio != NULL);
	for (int i = 0; i < n; i++)
		if (rows[i].kind == TRACK_ROW_TRACK)
			owned[i] = job.tracks[rows[i].index];
	/* A load applied again (a retry) replaces what an earlier one left. */
	free(d->owned);
	free(d->rows);
	free(d->releases);
	d->owned = owned;
	d->rows = rows;
	d->tracks = owned;
	d->capacity = max;
	d->count = n;
	d->releases = waiting_names;
	d->track_rows = job.count;
	d->coll_rows = 0;
	if (later) {
		memcpy(waiting_names, a->releases,
		       (size_t)a->release_count * sizeof(sp_release));
		d->loading_more = true;
	} else if (job.releases_named) {
		append_releases(d);
	}
	d->selected = d->count > 0 ? artist_first_item(rows, d->count) : 0;
	if (d->selected < 0)
		d->selected = 0;
	d->first = 0;
	d->state = DETAIL_READY;
	return true;
}

bool details_track_span(const detail_doc *d, int *first, int *count)
{
	*first = 0;
	*count = 0;
	if (!d || d->count <= 0)
		return false;
	if (!d->rows)
		*count = d->count;
	else
		*count = track_row_track_span(d->rows, d->count, first);
	return *count > 0;
}

/* The finished load into its document, unless the document moved on. */
static void apply(detail_doc *d)
{
	if (job.result != 0) {
		d->state = DETAIL_FAILED;
		snprintf(d->error, sizeof(d->error), "%s", job.error);
		return;
	}
	if (job.kind == DETAIL_ALBUM) {
		apply_album(d);
		return;
	}
	if (job.kind == DETAIL_PLAYLIST) {
		const sp_playlist_info *p = &job.playlist;
		snprintf(d->title, sizeof(d->title), "%s", p->name);
		snprintf(d->art, sizeof(d->art), "%s", p->art);
		d->count = 0;
		d->next_from = 0;
		append_page(d);
		d->selected = 0;
		d->first = 0;
		d->state = DETAIL_READY;
		return;
	} else {
		const sp_artist *a = &job.artist;
		snprintf(d->title, sizeof(d->title), "%s", a->name);
		snprintf(d->art, sizeof(d->art), "%s", a->art_large);
		snprintf(d->art_small, sizeof(d->art_small), "%s", a->art_small);
		d->total_tracks = a->track_count;
		free(d->bio);
		d->bio = NULL;
		if (a->bio[0]) {
			size_t n = strlen(a->bio) + 1;
			d->bio = malloc(n);   /* without the memory, no biography */
			if (d->bio)
				memcpy(d->bio, a->bio, n);
		}
		d->release_count = a->release_count;
		d->listeners = job.listeners;
		if ((job.count > 0 || a->release_count > 0) && apply_artist_rows(d))
			return;
	}
	d->count = job.count;
	memcpy(d->tracks, job.tracks, (size_t)job.count * sizeof(d->tracks[0]));
	d->selected = 0;
	d->first = 0;
	d->state = DETAIL_READY;
}

/* ---------------------------------------------------------- sync checks */

/* How many of a collection's tracks the diff takes from the index: a
 * playlist downloads with up to DETAIL_PLAYLIST_MAX, and a sync that has
 * not pruned yet may hold some more. */
#define SYNC_LOCAL_MAX (2 * DETAIL_PLAYLIST_MAX)

/* The list `gids` (`n`) of `uri` against its download as the index has it
 * now; nothing to do when it is not in the index. */
static sync_diff diff_with(const char *uri, const uint8_t (*gids)[16], int n)
{
	static uint8_t local[SYNC_LOCAL_MAX][16], excl[DL_EXCL_MAX][16];
	static uint8_t scratch[DETAIL_PLAYLIST_MAX + SYNC_LOCAL_MAX +
	                       DL_EXCL_MAX][16];
	const dl_index *idx = downloads_index();
	int c = idx ? dl_find_collection(idx, uri) : -1;
	if (c < 0)
		return (sync_diff){ 0, 0 };
	int nl = dl_collection_gids(idx, c, local, SYNC_LOCAL_MAX);
	int ne = dl_collection_excl_gids(idx, c, excl, DL_EXCL_MAX);
	if (nl > SYNC_LOCAL_MAX)
		nl = SYNC_LOCAL_MAX;
	if (ne > DL_EXCL_MAX)
		ne = DL_EXCL_MAX;
	sync_diff d = sync_compare(gids, n, (const uint8_t (*)[16])local, nl,
	                           (const uint8_t (*)[16])excl, ne, scratch,
	                           (int)(sizeof(scratch) / sizeof(scratch[0])));
	if (d.missing < 0)
		d = (sync_diff){ 0, 0 };
	return d;
}

/* `e`'s list against its download as the index has it now. */
static void make_diff(sync_entry *e)
{
	e->dl_generation = downloads_generation();
	e->diff = diff_with(e->uri, (const uint8_t (*)[16])e->gids, e->count);
}

/* `e` takes a list just read: `n` gids, read `ms` ago. */
static void finish_check(sync_entry *e, const uint8_t (*gids)[16], int n,
                         unsigned ms)
{
	if (n > DETAIL_PLAYLIST_MAX)
		n = DETAIL_PLAYLIST_MAX;
	memcpy(e->gids, gids, (size_t)n * 16);
	e->count = n;
	e->checked_at = osGetTime();
	e->state = SYNC_DONE;
	make_diff(e);
	downloads_log("%s: sync check +%d -%d (%u ms)", e->uri, e->diff.missing,
	              e->diff.extra, ms);
}

/* The check that has returned, into every level waiting for it. */
static bool apply_check(void)
{
	unsigned ms = (unsigned)(osGetTime() - job.started);
	bool any = false;
	for (int i = 0; i < DETAIL_STACKS; i++) {
		sync_entry *e = &syncs[i];
		if (e->state != SYNC_RUNNING || strcmp(e->uri, job.uri) != 0)
			continue;
		any = true;
		if (job.result == 0) {
			finish_check(e, (const uint8_t (*)[16])job.gids, job.gid_count,
			             ms);
		} else {
			e->state = SYNC_FAILED;
			downloads_log("%s: sync check failed (%u ms): %s", e->uri, ms,
			              job.error);
		}
	}
	return any;
}

/* Liked Songs' first load read its whole list: kept as gids, so its check
 * asks for nothing more. The worker has returned: liked_uris is still. */
static void keep_liked_gids(void)
{
	liked_gid_count = 0;
	for (int i = 0; i < liked_count && i < DETAIL_PLAYLIST_MAX; i++)
		if (dl_uri_gid(liked_uris[i], liked_gids[liked_gid_count]))
			liked_gid_count++;
	liked_read_at = osGetTime();
}

/* The diffs follow the downloads. True when one changed. */
static bool follow_syncs(void)
{
	unsigned now = downloads_generation();
	bool changed = false;
	for (int i = 0; i < DETAIL_STACKS; i++) {
		sync_entry *e = &syncs[i];
		if (e->state != SYNC_DONE || e->dl_generation == now)
			continue;
		sync_diff was = e->diff;
		make_diff(e);
		changed |= was.missing != e->diff.missing ||
		           was.extra != e->diff.extra;
	}
	return changed;
}

/* The sweep read `uri`'s list (`n` gids, `ms` ago): kept for main.c when
 * the download wants a sync (autosync_needed). */
static void sweep_found(const char *uri, const uint8_t (*gids)[16], int n,
                        unsigned ms)
{
	if (n > DETAIL_PLAYLIST_MAX)
		n = DETAIL_PLAYLIST_MAX;
	sync_diff d = diff_with(uri, gids, n);
	bool pending = false;
	int done = 0, count = 0, waiting = 0;
	downloads_collection_state(uri, &pending, &done, &count, &waiting);
	downloads_log("%s: sweep check +%d -%d, %d failed (%u ms)", uri,
	              d.missing, d.extra, count - done, ms);
	if (!autosync_needed(d, done, count))
		return;
	snprintf(sweep.uri, sizeof(sweep.uri), "%s", uri);
	memcpy(sweep.gids, gids, (size_t)n * 16);
	sweep.gid_count = n;
	sweep.ready = true;
	sweep.synced++;
}

/* The sweep's check that has returned. Never a document on screen. */
static bool apply_sweep(void)
{
	unsigned ms = (unsigned)(osGetTime() - job.started);
	if (!sweep.armed)
		return false;   /* switched off meanwhile */
	if (job.result == 0)
		sweep_found(job.uri, (const uint8_t (*)[16])job.gids, job.gid_count,
		            ms);
	else
		downloads_log("%s: sweep check failed (%u ms): %s", job.uri, ms,
		              job.error);
	return false;
}

/* Joins a load that has returned (it costs nothing then). True when it
 * changed a document on screen. */
static bool reap(void)
{
	if (!worker || !job.done)
		return false;
	__sync_synchronize();
	threadJoin(worker, U64_MAX);
	threadFree(worker);
	worker = NULL;
	secure_clear(job.token, sizeof(job.token));
	secure_clear(job.username, sizeof(job.username));

	if (job.check && job.sweep)
		return apply_sweep();
	if (job.check)
		return apply_check();
	if (!job.page && job.kind == DETAIL_PLAYLIST && job.result == 0 &&
	    strcmp(job.uri, SP_LIKED_URI) == 0)
		keep_liked_gids();

	detail_doc *d = &docs[job.doc];
	if (job.page) {
		if (job.cancel_requested || d->serial != job.serial ||
		    d->state != DETAIL_READY || !d->loading_more)
			return false;   /* still asked for if wanted: started again */
		d->loading_more = false;
		if (job.kind == DETAIL_ARTIST)
			append_releases(d);   /* whatever was named; never again */
		else if (job.result == 0 && job.kind == DETAIL_ALBUM)
			append_album_page(d, job.album.track_count < SP_PLAYLIST_PAGE
			                     ? job.album.track_count : SP_PLAYLIST_PAGE);
		else if (job.result == 0)
			append_page(d);
		else
			d->retry_at = osGetTime() + DETAIL_MORE_RETRY_MS;
		return on_top(job.doc);
	}
	if (job.cancel_requested || d->serial != job.serial ||
	    d->state != DETAIL_LOADING)
		return false;   /* still LOADING if wanted: started again */
	apply(d);
	return on_top(job.doc);
}

static void start(int slot, const char *host, const char *token,
                  const char *username)
{
	detail_doc *d = &docs[slot];
	memset(&job, 0, sizeof(job));
	job.kind = d->kind;
	job.page = d->state == DETAIL_READY;
	job.from = job.page ? d->next_from : 0;
	job.doc = slot;
	job.serial = d->serial;
	job.listeners = -1;
	snprintf(job.uri, sizeof(job.uri), "%s", d->uri);
	snprintf(job.host, sizeof(job.host), "%s", host);
	snprintf(job.token, sizeof(job.token), "%s", token);
	snprintf(job.username, sizeof(job.username), "%s",
	         username ? username : "");
	/* An artist's discography to name: the job works on its own copy. */
	if (job.page && d->kind == DETAIL_ARTIST && d->releases) {
		int n = d->release_count < SP_ARTIST_RELEASES_MAX
		    ? d->release_count : SP_ARTIST_RELEASES_MAX;
		memcpy(job.artist.releases, d->releases,
		       (size_t)n * sizeof(sp_release));
		job.artist.release_count = n;
	}
	/* An album's next page: its URIs, the job's own copy too. */
	if (job.page && d->kind == DETAIL_ALBUM && d->album_uris) {
		int n = d->album_uri_count - job.from;
		if (n > SP_PLAYLIST_PAGE)
			n = SP_PLAYLIST_PAGE;
		if (n < 0)
			n = 0;
		memcpy(job.album.track_uris, d->album_uris + job.from,
		       (size_t)n * sizeof(job.album.track_uris[0]));
		job.album.track_count = n;
	}
	/* Below the decoder, like every worker that can overlap playback. */
	worker = threadCreate(worker_main, NULL, DETAIL_WORKER_STACK,
	                      background_priority(), -2, false);
	if (!worker)
		secure_clear(job.username, sizeof(job.username));
	if (!worker && job.page) {
		secure_clear(job.token, sizeof(job.token));
		d->loading_more = false;
		d->retry_at = osGetTime() + DETAIL_MORE_RETRY_MS;
	} else if (!worker) {
		secure_clear(job.token, sizeof(job.token));
		d->state = DETAIL_FAILED;
		snprintf(d->error, sizeof(d->error), "%s",
		         tr(STR_ERR_DETAIL_THREAD));
	}
}

/* The next document waiting for its load: only levels on top, since a
 * buried one is not on screen and loads when it surfaces. */
static int waiting(app_tab active)
{
	int first = detail_tab_stack(active);
	for (int k = 0; k < DETAIL_STACKS; k++) {
		int i = first < 0 ? k : (first + k) % DETAIL_STACKS;
		int top = detail_stack_top(&stacks[i]);
		if (top >= 0 && docs[top].kind != DETAIL_TRACK &&
		    (docs[top].state == DETAIL_LOADING ||
		     (docs[top].state == DETAIL_READY && docs[top].loading_more)))
			return top;
	}
	return -1;
}

/* Whether `d` is a downloaded playlist to check now: on screen with its
 * first page in (a playlist's check waits for it), or its copy on the
 * card; fully in the index, not waiting to be resolved; and online. */
static bool checkable(const detail_doc *d)
{
	bool playlist = (d->kind == DETAIL_PLAYLIST && d->state == DETAIL_READY) ||
	                (d->kind == DETAIL_OFFLINE_COLLECTION && !d->offline_album);
	if (!playlist || !downloads_online())
		return false;
	bool pending;
	int done, count, queued;
	return downloads_collection_state(d->uri, &pending, &done, &count,
	                                  &queued) && !pending;
}

/* An entry of `uri` in `state`, other than `not`, or NULL. */
static sync_entry *other_entry(const char *uri, sync_state state,
                               const sync_entry *not)
{
	for (int i = 0; i < DETAIL_STACKS; i++)
		if (&syncs[i] != not && syncs[i].state == state &&
		    strcmp(syncs[i].uri, uri) == 0)
			return &syncs[i];
	return NULL;
}

/* Each stack's top level, if it is a downloaded playlist opened anew,
 * gets its check: a recent one of the same playlist, Liked Songs' own
 * list, one already on its way, or else a request. Returns the stack whose
 * check is to be asked for, active tab first, or -1. */
static int plan_checks(app_tab active)
{
	/* What each stack's top was last judged as, so that a level that is
	 * not one to check is not looked up again every frame: only once it,
	 * its state or the downloads (online or not included) change. */
	static struct {
		int slot;
		unsigned serial, dl_generation;
		detail_state state;
	} judged[DETAIL_STACKS];
	uint64_t now = osGetTime();
	unsigned generation = downloads_generation();
	int first = detail_tab_stack(active);
	int run = -1;
	for (int k = 0; k < DETAIL_STACKS; k++) {
		int i = first < 0 ? k : (first + k) % DETAIL_STACKS;
		int top = detail_stack_top(&stacks[i]);
		if (top < 0)
			continue;
		const detail_doc *d = &docs[top];
		sync_entry *e = &syncs[i];
		if (strcmp(e->uri, d->uri) == 0 && e->slot == top &&
		    e->serial == d->serial) {
			/* This opening's: once, unless asked again. */
			if (e->state == SYNC_WAITING && run < 0 && downloads_online())
				run = i;
			continue;
		}
		if (judged[i].slot == top && judged[i].serial == d->serial &&
		    judged[i].dl_generation == generation &&
		    judged[i].state == d->state)
			continue;
		judged[i].slot = top;
		judged[i].serial = d->serial;
		judged[i].dl_generation = generation;
		judged[i].state = d->state;
		if (!checkable(d))
			continue;
		sync_entry *fresh = other_entry(d->uri, SYNC_DONE, NULL);
		if (fresh && now - fresh->checked_at >= SYNC_FRESH_MS)
			fresh = NULL;
		sync_entry *going = other_entry(d->uri, SYNC_RUNNING, e);
		if (fresh || going) {
			if (fresh != e)
				*e = fresh ? *fresh : *going;
		} else {
			memset(e, 0, sizeof(*e));
			snprintf(e->uri, sizeof(e->uri), "%s", d->uri);
			e->state = SYNC_WAITING;
			if (strcmp(d->uri, SP_LIKED_URI) == 0 && liked_read_at &&
			    now - liked_read_at < SYNC_FRESH_MS)
				finish_check(e, (const uint8_t (*)[16])liked_gids,
				             liked_gid_count, 0);
			else if (run < 0)
				run = i;
		}
		e->slot = top;
		e->serial = d->serial;
	}
	return run;
}

/* Asks the worker for stack `i`'s check. */
static void start_check(int i, const char *host, const char *token,
                        const char *username)
{
	sync_entry *e = &syncs[i];
	memset(&job, 0, sizeof(job));
	job.check = true;
	job.doc = -1;
	job.started = osGetTime();
	snprintf(job.uri, sizeof(job.uri), "%s", e->uri);
	snprintf(job.host, sizeof(job.host), "%s", host);
	snprintf(job.token, sizeof(job.token), "%s", token);
	snprintf(job.username, sizeof(job.username), "%s",
	         username ? username : "");
	worker = threadCreate(worker_main, NULL, DETAIL_WORKER_STACK,
	                      background_priority(), -2, false);
	if (!worker) {
		secure_clear(job.token, sizeof(job.token));
		secure_clear(job.username, sizeof(job.username));
		e->state = SYNC_FAILED;
		return;
	}
	/* Every level waiting for the same list takes this one. */
	for (int k = 0; k < DETAIL_STACKS; k++)
		if (syncs[k].state == SYNC_WAITING &&
		    strcmp(syncs[k].uri, e->uri) == 0)
			syncs[k].state = SYNC_RUNNING;
}

sync_state details_sync(const char *uri, int *missing, int *extra)
{
	const sync_entry *found = NULL;
	for (int i = 0; uri && i < DETAIL_STACKS && !found; i++)
		if (syncs[i].state != SYNC_NONE && strcmp(syncs[i].uri, uri) == 0)
			found = &syncs[i];
	if (missing)
		*missing = found && found->state == SYNC_DONE ? found->diff.missing
		                                              : 0;
	if (extra)
		*extra = found && found->state == SYNC_DONE ? found->diff.extra : 0;
	return found ? found->state : SYNC_NONE;
}

int details_sync_gids(const char *uri, const uint8_t (**gids)[16])
{
	const sync_entry *e = other_entry(uri ? uri : "", SYNC_DONE, NULL);
	*gids = e ? (const uint8_t (*)[16])e->gids : NULL;
	return e ? e->count : 0;
}

void details_sync_retry(const char *uri)
{
	for (int i = 0; uri && i < DETAIL_STACKS; i++)
		if (syncs[i].state != SYNC_RUNNING && syncs[i].state != SYNC_NONE &&
		    strcmp(syncs[i].uri, uri) == 0)
			syncs[i].state = SYNC_WAITING;
}

/* ------------------------------------------------------ the sweep on start */

/* The sweep's next playlist to ask the service for, or NULL. Those that
 * cannot be checked now are passed over, and a recent list of the same
 * playlist (a level's check, Liked Songs' own load) is taken with no
 * request. Waits while a sync found is not taken yet. */
static const char *sweep_next(void)
{
	if (!sweep.armed || sweep.ready || !downloads_online())
		return NULL;
	if (!sweep.listed) {
		const dl_index *idx = downloads_index();
		if (!idx)
			return NULL;   /* the index is still loading */
		sweep.count = autosync_list(idx, sweep.uris, DL_COLLS_MAX);
		sweep.next = 0;
		sweep.listed = true;
		downloads_log("sweep: %d playlists to check", sweep.count);
	}
	uint64_t now = osGetTime();
	while (sweep.next < sweep.count && !sweep.ready) {
		const char *uri = sweep.uris[sweep.next++];
		bool pending = false;
		int done = 0, count = 0, waiting = 0;
		bool known = downloads_collection_state(uri, &pending, &done, &count,
		                                        &waiting);
		if (!autosync_checkable(known, pending, waiting)) {
			downloads_log("%s: sweep passes over it", uri);
			continue;
		}
		const sync_entry *fresh = other_entry(uri, SYNC_DONE, NULL);
		if (fresh && now - fresh->checked_at < SYNC_FRESH_MS) {
			sweep_found(uri, (const uint8_t (*)[16])fresh->gids, fresh->count,
			            0);
			continue;
		}
		if (strcmp(uri, SP_LIKED_URI) == 0 && liked_read_at &&
		    now - liked_read_at < SYNC_FRESH_MS) {
			sweep_found(uri, (const uint8_t (*)[16])liked_gids,
			            liked_gid_count, 0);
			continue;
		}
		return uri;
	}
	return NULL;
}

/* Asks the worker for `uri`'s list, for the sweep. */
static void start_sweep_check(const char *uri, const char *host,
                              const char *token, const char *username)
{
	memset(&job, 0, sizeof(job));
	job.check = true;
	job.sweep = true;
	job.doc = -1;
	job.started = osGetTime();
	snprintf(job.uri, sizeof(job.uri), "%s", uri);
	snprintf(job.host, sizeof(job.host), "%s", host);
	snprintf(job.token, sizeof(job.token), "%s", token);
	snprintf(job.username, sizeof(job.username), "%s",
	         username ? username : "");
	worker = threadCreate(worker_main, NULL, DETAIL_WORKER_STACK,
	                      background_priority(), -2, false);
	if (!worker) {
		secure_clear(job.token, sizeof(job.token));
		secure_clear(job.username, sizeof(job.username));
		downloads_log("%s: sweep check not started", uri);
	}
}

void details_autosync_start(void)
{
	memset(&sweep, 0, sizeof(sweep));
	sweep.armed = true;
}

void details_autosync_cancel(void)
{
	memset(&sweep, 0, sizeof(sweep));
}

bool details_autosync_peek(const char **uri, const uint8_t (**gids)[16],
                           int *n)
{
	if (!sweep.armed || !sweep.ready)
		return false;
	*uri = sweep.uri;
	*gids = (const uint8_t (*)[16])sweep.gids;
	*n = sweep.gid_count;
	return true;
}

void details_autosync_taken(void)
{
	sweep.ready = false;
}

bool details_autosync_finished(int *synced)
{
	if (!sweep.armed || !sweep.listed || sweep.ready ||
	    sweep.next < sweep.count || (worker && job.sweep))
		return false;
	if (synced)
		*synced = sweep.synced;
	downloads_log("sweep: done, %d synced", sweep.synced);
	memset(&sweep, 0, sizeof(sweep));
	return true;
}

/* ----------------------------------------------------------- the stacks */

/* A fresh document on top of `tab`'s stack, or NULL for a tab without
 * details. */
static detail_doc *push(app_tab tab)
{
	detail_stack *s = stack_of(tab);
	if (!s)
		return NULL;
	if (s->count >= DETAIL_DEPTH)
		forget_load(detail_stack_drop_oldest(s));
	int slot = detail_pool_free(stacks);
	if (slot < 0)
		return NULL;   /* cannot happen: see detail_pool_free */
	detail_doc *d = &docs[slot];
	unsigned serial = d->serial + 1;
	/* No stack holds it, and nothing else points at its buffer: the view
	 * re-sets its list before it draws a level again. */
	free(d->owned);
	free(d->rows);
	free(d->releases);
	free(d->bio);
	free(d->album_uris);
	memset(d, 0, sizeof(*d));
	d->listeners = -1;
	d->serial = serial;
	d->tracks = d->inline_tracks;
	d->capacity = DETAIL_MAX_TRACKS;
	detail_stack_push(s, slot);
	return d;
}

bool details_active(app_tab tab)
{
	detail_stack *s = stack_of(tab);
	return s && s->count > 0;
}

detail_doc *details_top(app_tab tab)
{
	detail_stack *s = stack_of(tab);
	int top = s ? detail_stack_top(s) : -1;
	return top >= 0 ? &docs[top] : NULL;
}

void details_open_track(app_tab tab, const sp_track *list, int count,
                        int index, bool single)
{
	if (!list || index < 0 || index >= count)
		return;
	/* A longer list keeps a window around the track. */
	int from = 0;
	if (count > DETAIL_MAX_TRACKS) {
		from = index - DETAIL_MAX_TRACKS / 2;
		if (from < 0)
			from = 0;
		if (from > count - DETAIL_MAX_TRACKS)
			from = count - DETAIL_MAX_TRACKS;
		count = DETAIL_MAX_TRACKS;
	}
	detail_doc *d = push(tab);
	if (!d)
		return;
	d->kind = DETAIL_TRACK;
	d->state = DETAIL_READY;
	d->single = single;
	memcpy(d->tracks, list + from, (size_t)count * sizeof(d->tracks[0]));
	d->count = count;
	d->selected = index - from;
	const sp_track *t = &d->tracks[d->selected];
	/* A track URI always fits; a longer one is not a track's, and cut short
	 * it would name another, so it is left out. */
	size_t uri_len = strlen(t->uri);
	if (uri_len < sizeof(d->uri))
		memcpy(d->uri, t->uri, uri_len + 1);
	else
		d->uri[0] = '\0';
	snprintf(d->title, sizeof(d->title), "%s", t->name);
	snprintf(d->subtitle, sizeof(d->subtitle), "%s", t->artist);
	snprintf(d->art, sizeof(d->art), "%s", t->art_large);
	snprintf(d->art_small, sizeof(d->art_small), "%s", t->art_small);
	d->year = t->year;
}

static void open_entity(app_tab tab, detail_kind kind, const char *uri)
{
	if (!uri || !uri[0] || !stack_of(tab))
		return;
	/* Whatever loads now is not what the user is after any more; if it is
	 * still on a stack it loads again later. */
	if (worker)
		job.cancel_requested = true;
	detail_doc *d = push(tab);
	if (!d)
		return;
	d->kind = kind;
	d->state = DETAIL_LOADING;
	snprintf(d->uri, sizeof(d->uri), "%s", uri);
	if (kind == DETAIL_PLAYLIST) {
		/* Made once, at its full size: a buffer that grew would move under
		 * the list and the thumbnails pointing into it. Without the memory
		 * the playlist still shows its first DETAIL_MAX_TRACKS. */
		d->owned = malloc(DETAIL_PLAYLIST_MAX * sizeof(sp_track));
		if (d->owned) {
			d->tracks = d->owned;
			d->capacity = DETAIL_PLAYLIST_MAX;
		}
	}
}

void details_open_album(app_tab tab, const char *uri)
{
	open_entity(tab, DETAIL_ALBUM, uri);
}

void details_open_artist(app_tab tab, const char *uri)
{
	open_entity(tab, DETAIL_ARTIST, uri);
}

void details_open_playlist(app_tab tab, const char *uri)
{
	open_entity(tab, DETAIL_PLAYLIST, uri);
}

/* ------------------------------------------------------------- offline */

static bool offline(const detail_doc *d)
{
	return d->kind == DETAIL_DOWNLOADS || d->kind == DETAIL_OFFLINE_COLLECTION;
}

/* A collection as a row of the Downloads list: its name, who it is by, its
 * cover. */
static void collection_as_track(const dl_collection *c, sp_track *t)
{
	memset(t, 0, sizeof(*t));
	snprintf(t->uri, sizeof(t->uri), "%s", c->uri);
	snprintf(t->name, sizeof(t->name), "%s",
	         strcmp(c->uri, SP_LIKED_URI) == 0 ? tr(STR_LIKED_SONGS) : c->name);
	snprintf(t->artist, sizeof(t->artist), "%s", c->subtitle);
	snprintf(t->art_small, sizeof(t->art_small), "%s", c->art);
	snprintf(t->art_large, sizeof(t->art_large), "%s", c->art);
}

/* Fills an offline document from the index. True when what it lists
 * changed; then its serial moves on, so the view and the card take it as
 * new, with the focus kept on the same track or collection. */
static bool fill_offline(detail_doc *d)
{
	static track_row before[DETAIL_PLAYLIST_MAX];
	static offline_item scratch[DL_TRACKS_MAX];
	const dl_index *idx = downloads_index();
	d->dl_generation = downloads_generation();
	if (!d->rows || !d->owned) {
		d->state = DETAIL_READY;
		return false;
	}
	int old_count = d->count;
	memcpy(before, d->rows, (size_t)old_count * sizeof(before[0]));
	char kept[sizeof(d->tracks[0].uri)] = "";
	if (d->count > 0)
		snprintf(kept, sizeof(kept), "%s", d->tracks[d->selected].uri);

	int n = 0;
	if (d->kind == DETAIL_DOWNLOADS) {
		int colls;
		n = offline_home_rows(idx, d->rows, d->capacity, scratch, &colls);
		for (int i = 0; i < n; i++) {
			const track_row *r = &d->rows[i];
			if (r->kind == TRACK_ROW_TRACK)
				downloads_track_to_sp(&idx->tracks[r->index], &d->tracks[i]);
			else
				collection_as_track(&idx->colls[r->index], &d->tracks[i]);
		}
		d->coll_rows = colls;
		d->track_rows = n - colls;
	} else {
		int c = idx ? dl_find_collection(idx, d->uri) : -1;
		n = offline_collection_rows(idx, c, d->rows, d->capacity);
		d->bytes = 0;
		for (int i = 0; i < n; i++) {
			const dl_track *t = &idx->tracks[d->rows[i].index];
			downloads_track_to_sp(t, &d->tracks[i]);
			if (t->state == DL_DONE)
				d->bytes += t->size;
		}
		if (c >= 0) {
			const dl_collection *coll = &idx->colls[c];
			snprintf(d->title, sizeof(d->title), "%s",
			         strcmp(coll->uri, SP_LIKED_URI) == 0
			         ? tr(STR_LIKED_SONGS) : coll->name);
			snprintf(d->subtitle, sizeof(d->subtitle), "%s", coll->subtitle);
			snprintf(d->art, sizeof(d->art), "%s", coll->art);
			snprintf(d->art_small, sizeof(d->art_small), "%s", coll->art);
			d->offline_album = coll->kind == DL_COLL_ALBUM;
		}
		d->total_tracks = n;
	}
	d->count = n;
	d->state = DETAIL_READY;

	int selected = 0;
	for (int i = 0; kept[0] && i < n; i++)
		if (strcmp(d->tracks[i].uri, kept) == 0) {
			selected = i;
			break;
		}
	int on = track_row_first_on(d->rows, n, selected);
	d->selected = on < 0 ? 0 : on;
	/* `first` counts the slot of the buttons that lead a collection's list
	 * (list_frame_led): the focus may sit one slot under it. */
	int lead = d->kind == DETAIL_DOWNLOADS ? 0 : list_frame_led().lead;
	if (d->first > d->selected + lead)
		d->first = d->selected + lead;
	bool same = n == old_count &&
	            memcmp(before, d->rows, (size_t)n * sizeof(before[0])) == 0;
	if (!same)
		d->serial++;
	return !same;
}

static void open_offline(app_tab tab, detail_kind kind, const char *uri)
{
	detail_doc *d = push(tab);
	if (!d)
		return;
	d->kind = kind;
	d->state = DETAIL_READY;
	snprintf(d->uri, sizeof(d->uri), "%s", uri);
	/* Made once at their full size, like a playlist's: the list and the
	 * thumbnails point into them. Without the memory the level is empty. */
	d->owned = malloc(DETAIL_PLAYLIST_MAX * sizeof(sp_track));
	d->rows = malloc(DETAIL_PLAYLIST_MAX * sizeof(track_row));
	if (d->owned && d->rows) {
		d->tracks = d->owned;
		d->capacity = DETAIL_PLAYLIST_MAX;
	}
	fill_offline(d);
	d->selected = track_row_first_on(d->rows, d->count, 0);
	if (d->selected < 0)
		d->selected = 0;
	d->first = 0;
}

void details_open_downloads(app_tab tab)
{
	open_offline(tab, DETAIL_DOWNLOADS, DL_HOME_URI);
}

void details_open_offline_collection(app_tab tab, const char *uri)
{
	if (uri && uri[0])
		open_offline(tab, DETAIL_OFFLINE_COLLECTION, uri);
}

/* The downloads changed: every offline level on a stack follows. True
 * when one on top changed. */
static bool follow_downloads(void)
{
	unsigned now = downloads_generation();
	bool changed = false;
	for (int s = 0; s < DETAIL_STACKS; s++)
		for (int i = 0; i < stacks[s].count; i++) {
			int slot = stacks[s].slot[i];
			detail_doc *d = &docs[slot];
			if (offline(d) && d->dl_generation != now &&
			    fill_offline(d) && on_top(slot))
				changed = true;
		}
	return changed;
}

bool details_back(app_tab tab)
{
	detail_stack *s = stack_of(tab);
	int slot = s ? detail_stack_pop(s) : -1;
	if (slot < 0)
		return false;
	forget_load(slot);
	return true;
}

void details_follow(app_tab tab)
{
	detail_doc *d = details_top(tab);
	if (!d || (d->kind != DETAIL_PLAYLIST && d->kind != DETAIL_ALBUM) ||
	    d->state != DETAIL_READY ||
	    !d->more || d->loading_more || osGetTime() < d->retry_at)
		return;
	if (detail_wants_more(d->first, d->selected, RESULTS_PER_PAGE, d->count,
	                      DETAIL_MORE_AHEAD))
		d->loading_more = true;
}

void details_retry(app_tab tab)
{
	detail_doc *d = details_top(tab);
	if (!d || d->kind == DETAIL_TRACK || d->state != DETAIL_FAILED)
		return;
	d->state = DETAIL_LOADING;
	d->error[0] = '\0';
}

void details_clear(app_tab tab)
{
	detail_stack *s = stack_of(tab);
	if (!s)
		return;
	for (int i = 0; i < s->count; i++)
		forget_load(s->slot[i]);
	detail_stack_clear(s);
}

bool details_poll(app_tab active, const char *host, const char *token,
                  const char *username)
{
	bool changed = reap();
	changed |= follow_downloads();
	changed |= follow_syncs();
	/* Liked Songs' list from its own load is taken without the worker. */
	int check = plan_checks(active);
	if (!worker && host && host[0] && token && token[0]) {
		/* A load the list waits for goes before a check. */
		int slot = waiting(active);
		if (slot >= 0) {
			start(slot, host, token, username);
			changed |= docs[slot].state == DETAIL_FAILED;
		} else if (check >= 0) {
			start_check(check, host, token, username);
		} else {
			/* The sweep on start last, when nothing on screen waits. */
			const char *uri = sweep_next();
			if (uri)
				start_sweep_check(uri, host, token, username);
		}
	}
	return changed;
}

void details_stop(void)
{
	if (worker) {
		job.cancel_requested = true;
		threadJoin(worker, U64_MAX);
		threadFree(worker);
		worker = NULL;
	}
	secure_clear(job.token, sizeof(job.token));
	secure_clear(job.username, sizeof(job.username));
	secure_clear(liked_uris, sizeof(liked_uris));
	liked_count = liked_total = 0;
	liked_gid_count = 0;
	liked_read_at = 0;
	memset(syncs, 0, sizeof(syncs));
	memset(&sweep, 0, sizeof(sweep));
	for (int i = 0; i < DETAIL_STACKS; i++)
		detail_stack_clear(&stacks[i]);
	/* Nothing shows them any more: the views re-set their lists on the
	 * next session's first level. */
	for (int i = 0; i < DETAIL_POOL; i++) {
		free(docs[i].owned);
		free(docs[i].rows);
		free(docs[i].releases);
		free(docs[i].bio);
		free(docs[i].album_uris);
		docs[i].album_uris = NULL;
		docs[i].bio = NULL;
		docs[i].bio_open = false;
		docs[i].owned = NULL;
		docs[i].rows = NULL;
		docs[i].releases = NULL;
		docs[i].loading_more = false;
		docs[i].tracks = docs[i].inline_tracks;
		docs[i].capacity = DETAIL_MAX_TRACKS;
		docs[i].count = 0;
	}
}
