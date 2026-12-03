/* Playlist download sync, phase 0: what a playlist's revision and track
 * list cost and say, measured on the console before the sync relies on
 * them.
 *
 * The playlist comes from probe_sync.txt beside the .3dsx (a URI, a share
 * link, or "liked" for Liked Songs); without the file, the first playlist
 * of the downloads index.
 *
 *   P1 /playlist/v2/playlist/<id>?decorate=revision,length&length=0: the
 *      revision (field 1 of SelectedListContent), its length, the total.
 *   P2 the whole list in one request (from=0&length=500, no attributes):
 *      bytes, ms, whether it fits http3ds's default cap; then ten pages of
 *      50 on the same link, for comparison, and the detail's first page.
 *      Then sp_playlist_gids_s, which must give the same list.
 *   P3 the list against the index's R lines for that collection: what is
 *      on the service and not in the index, and the other way round.
 *   P4 a copy of a downloaded .enc, opened as the player opens it: is it
 *      deleted while open, and can it still be read? The download itself
 *      is never touched.
 *
 * Then: "edit the playlist on another device (add one, remove one, move
 * one) and press A", and P1-P2 again, with what changed. And once more
 * after renaming it only, for P1.
 *
 * The log carries URIs, sizes and times; never a token or the username.
 */
#include <3ds.h>
#include <ctype.h>
#include <malloc.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "ap3ds.h"
#include "cfg3ds.h"
#include "dl_store.h"
#include "downloads_logic.h"
#include "http3ds.h"
#include "login5.h"
#include "meta_parse.h"
#include "pair3ds.h"
#include "proto3ds.h"
#include "spclient.h"
#include "spotify_id.h"
#include "tls3ds.h"

#define SOC_BUFFER   0x100000
/* Large enough to measure a reply over http3ds's default 512 KB cap. */
#define REPLY_LIMIT  (4 * 1024 * 1024)
#define DEFAULT_CAP  (512 * 1024)
#define LIST_MAX     500
#define PAGE         50
#define SHOWN        10

typedef struct {
	char host[128];
	char token[1024];          /* login5 access token: never printed */
	char username[128];        /* never printed */
} net_ctx;

/* One pass of P1 and P2. */
typedef struct {
	int     rev_status;
	uint8_t revision[64];
	int     rev_len;
	int     length;
	char    uris[LIST_MAX][SP_URI_MAX];
	int     count;
	int     items;
} pass;

static FILE *log_file;
static net_ctx net;
static char target[SP_URI_MAX];
static bool liked;
static dl_index *idx;
static pass passes[3];

/* --------------------------------------------------------------- output */

static void emit(bool screen, const char *fmt, va_list ap)
{
	char line[768];
	vsnprintf(line, sizeof(line), fmt, ap);
	if (screen) {
		fputs(line, stdout);
		fputs(line, stderr);
	}
	if (log_file) {
		fputs(line, log_file);
		fflush(log_file);
	}
}

static void say(const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	emit(true, fmt, ap);
	va_end(ap);
}

static void note(const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	emit(false, fmt, ap);
	va_end(ap);
}

static void data_path(const char *name, char *out, size_t outlen)
{
	char dir[256];
	cfg_dir(dir, sizeof(dir));
	snprintf(out, outlen, "%s%s", dir[0] ? dir : "sdmc:/", name);
}

static void open_log(void)
{
	char p[320];
	data_path("probe_sync.log", p, sizeof(p));
	log_file = fopen(p, "w");
	if (!log_file)
		log_file = fopen("sdmc:/probe_sync.log", "w");
}

static void frame(void)
{
	gfxFlushBuffers();
	gfxSwapBuffers();
	gspWaitForVBlank();
}

static double now_ms(void)
{
	return (double)svcGetSystemTick() / (SYSCLOCK_ARM11 / 1000.0);
}

static void hex(const uint8_t *p, int n, char *out, size_t outlen)
{
	size_t o = 0;
	for (int i = 0; i < n && o + 3 < outlen; i++)
		o += (size_t)snprintf(out + o, outlen - o, "%02x", p[i]);
	out[o] = '\0';
}

/* Waits for A (true) or B (false); START leaves too. */
static bool wait_a(void)
{
	while (aptMainLoop()) {
		hidScanInput();
		u32 down = hidKeysDown();
		if (down & KEY_A)
			return true;
		if (down & (KEY_B | KEY_START))
			return false;
		frame();
	}
	return false;
}

/* ------------------------------------------------------------- the target */

static bool id_from_text(const char *s, char out[SP_ID_LEN + 1])
{
	const char *p = strstr(s, "playlist:");
	if (!p)
		p = strstr(s, "playlist/");
	p = p ? p + 9 : s;
	while (*p == ' ' || *p == '\t')
		p++;
	int k = 0;
	while (k < SP_ID_LEN && isalnum((unsigned char)p[k]))
		k++;
	if (k != SP_ID_LEN || isalnum((unsigned char)p[SP_ID_LEN]))
		return false;
	memcpy(out, p, SP_ID_LEN);
	out[SP_ID_LEN] = '\0';
	uint8_t gid[16];
	return sp_gid_from_id(out, gid);
}

static void load_index(void)
{
	idx = malloc(sizeof(dl_index));
	if (!idx) {
		say("no memory for the index\n");
		return;
	}
	char err[96];
	dl_store_init();
	if (dl_store_load(idx, err, sizeof(err)) != 0) {
		say("index unreadable: %s\n", err);
		dl_index_clear(idx);
	}
	say("index: %d tracks, %d collections, %d refs\n", idx->track_count,
	    idx->coll_count, idx->ref_count);
}

static bool pick_target(void)
{
	char p[320];
	data_path("probe_sync.txt", p, sizeof(p));
	FILE *f = fopen(p, "r");
	if (f) {
		char line[256];
		if (fgets(line, sizeof(line), f)) {
			char id[SP_ID_LEN + 1];
			if (strstr(line, "liked") || strstr(line, SP_LIKED_URI)) {
				snprintf(target, sizeof(target), "%s", SP_LIKED_URI);
			} else if (id_from_text(line, id)) {
				snprintf(target, sizeof(target), "spotify:playlist:%s", id);
			}
		}
		fclose(f);
		if (target[0])
			say("target from probe_sync.txt: %s\n", target);
	}
	for (int c = 0; !target[0] && idx && c < idx->coll_count; c++)
		if (idx->colls[c].kind == DL_COLL_PLAYLIST) {
			snprintf(target, sizeof(target), "%s", idx->colls[c].uri);
			say("target from the index: %s\n", target);
		}
	if (!target[0]) {
		say("No playlist: write one in probe_sync.txt.\n");
		return false;
	}
	liked = strcmp(target, SP_LIKED_URI) == 0;
	return true;
}

/* ---------------------------------------------------------------- network */

static bool net_setup(void)
{
	char err[256];
	static char stored[512];
	if (!cfg_load_refresh_token(stored, sizeof(stored))) {
		say("Not paired. Pair in the app first.\n");
		return false;
	}
	static spotify_tokens tok;
	say("signing in...\n");
	if (token_refresh(stored, &tok, err, sizeof(err)) != 0) {
		say("   %s\n", err);
		return false;
	}
	if (tok.refresh_token[0] && strcmp(tok.refresh_token, stored) != 0)
		cfg_save_refresh_token(tok.refresh_token, tok.scope);
	memset(stored, 0, sizeof(stored));
	char device_id[64];
	ap_device_id(device_id, sizeof(device_id));

	static ap_candidate cands[AP_MAX_CANDIDATES];
	int ncands = ap_resolve_list(cands, AP_MAX_CANDIDATES, err, sizeof(err));
	if (ncands < 1) {
		say("   %s\n", err);
		return false;
	}
	ap_info info;
	int tried = 0;
	ap_session *ap = ap_login_any(cands, ncands, tok.access_token, device_id,
	                              &info, &tried, err, sizeof(err));
	memset(&tok, 0, sizeof(tok));
	if (!ap) {
		say("   %s\n", err);
		return false;
	}
	static login5_token l5;
	int rc = login5_from_credentials(info.username, info.reusable,
	                                 info.reusable_len, device_id, &l5,
	                                 err, sizeof(err));
	ap_close(ap);
	if (rc != 0) {
		say("   login5: %s\n", err);
		return false;
	}
	snprintf(net.token, sizeof(net.token), "%s", l5.access_token);
	snprintf(net.username, sizeof(net.username), "%s", info.username);
	memset(&l5, 0, sizeof(l5));
	memset(&info, 0, sizeof(info));
	char ignored[128];
	sp_resolve(net.host, sizeof(net.host), ignored, sizeof(ignored));
	say("   ok; spclient %s\n\n", net.host);
	return true;
}

/* GET `path` as protobuf on the session; the status, or -1. */
static int get(http_session *s, const char *path, http_reply *r, double *ms)
{
	double t0 = now_ms();
	int rc = http_session_request(s, path, "GET", net.token, NULL,
	                              "application/x-protobuf", NULL, 0,
	                              REPLY_LIMIT, r);
	*ms = now_ms() - t0;
	if (rc != 0) {
		note("      %s\n", r->err);
		return -1;
	}
	return r->status;
}

/* The track URIs of a SelectedListContent into `p`, from position `at`. */
static int read_items(const uint8_t *body, size_t len, pass *p)
{
	pbv contents;
	if (!pb_get_bytes(body, len, 5, &contents))
		return 0;
	size_t at = 0;
	pbv item;
	int items = 0;
	while (pb_next_bytes(&contents, 3, &at, &item)) {
		items++;
		pbv u;
		if (!pb_get_bytes(item.p, item.len, 1, &u) ||
		    u.len < 15 || u.len >= SP_URI_MAX ||
		    memcmp(u.p, "spotify:track:", 14) != 0 || p->count >= LIST_MAX)
			continue;
		memcpy(p->uris[p->count], u.p, u.len);
		p->uris[p->count][u.len] = '\0';
		p->count++;
	}
	p->items += items;
	return items;
}

static void step_revision(http_session *s, pass *p)
{
	if (liked) {
		say("P1 Liked Songs: no playlist revision to ask for\n");
		return;
	}
	char path[192];
	snprintf(path, sizeof(path),
	         "/playlist/v2/playlist/%s?decorate=revision,length"
	         "&from=0&length=0", target + 17);
	http_reply r;
	double ms;
	p->rev_status = get(s, path, &r, &ms);
	if (p->rev_status != 200) {
		say("P1 header: HTTP %d (%.0f ms)\n", p->rev_status, ms);
		if (p->rev_status > 0)
			http_reply_free(&r);
		return;
	}
	pbv rev;
	if (pb_get_bytes((const uint8_t *)r.body, r.len, 1, &rev)) {
		p->rev_len = (int)rev.len;
		memcpy(p->revision, rev.p,
		       rev.len < sizeof(p->revision) ? rev.len : sizeof(p->revision));
	} else {
		p->rev_len = -1;
	}
	uint64_t length = 0;
	if (pb_get_varint((const uint8_t *)r.body, r.len, 2, &length))
		p->length = (int)length;
	char h[160];
	hex(p->revision, p->rev_len > 0 ? (p->rev_len < 64 ? p->rev_len : 64) : 0,
	    h, sizeof(h));
	say("P1 header: %u bytes, %.0f ms; length %d; revision %d bytes\n",
	    (unsigned)r.len, ms, p->length, p->rev_len);
	note("   revision %s\n", p->rev_len > 0 ? h : "(none)");
	http_reply_free(&r);
}

static void step_list(http_session *s, pass *p)
{
	p->count = p->items = 0;
	if (liked) {
		static char liked_uris[LIST_MAX][SP_URI_MAX];
		char err[160];
		int total = 0;
		double t0 = now_ms();
		int n = sp_liked_s(s, net.token, net.username, liked_uris, LIST_MAX,
		                   &total, err, sizeof(err));
		double ms = now_ms() - t0;
		if (n < 0) {
			say("P2 liked: %s\n", err);
			return;
		}
		memcpy(p->uris, liked_uris, (size_t)n * SP_URI_MAX);
		p->count = p->items = n;
		say("P2 liked: %d of %d, %.0f ms\n", n, total, ms);
		return;
	}
	char path[192];
	http_reply r;
	double ms;
	snprintf(path, sizeof(path),
	         "/playlist/v2/playlist/%s?decorate=length&from=0&length=%d",
	         target + 17, LIST_MAX);
	int st = get(s, path, &r, &ms);
	if (st != 200) {
		say("P2 whole: HTTP %d (%.0f ms)\n", st, ms);
		if (st > 0)
			http_reply_free(&r);
	} else {
		int items = read_items((const uint8_t *)r.body, r.len, p);
		say("P2 whole: %u bytes, %.0f ms, %d items, %d tracks%s\n",
		    (unsigned)r.len, ms, items, p->count,
		    r.len > DEFAULT_CAP ? " OVER THE DEFAULT CAP" : "");
		http_reply_free(&r);
	}

	/* The same in pages, to compare; the list kept is the whole one. */
	static pass paged;
	paged.count = paged.items = 0;
	double total_ms = 0;
	size_t bytes = 0;
	int pages = 0;
	for (int from = 0; from < LIST_MAX; from += PAGE) {
		snprintf(path, sizeof(path),
		         "/playlist/v2/playlist/%s?decorate=length&from=%d&length=%d",
		         target + 17, from, PAGE);
		st = get(s, path, &r, &ms);
		if (st != 200) {
			if (st > 0)
				http_reply_free(&r);
			break;
		}
		total_ms += ms;
		bytes += r.len;
		pages++;
		int items = read_items((const uint8_t *)r.body, r.len, &paged);
		http_reply_free(&r);
		if (items < PAGE)
			break;
	}
	say("P2 pages: %d of %d, %u bytes, %.0f ms, %d tracks%s\n", pages, PAGE,
	    (unsigned)bytes, total_ms, paged.count,
	    paged.count == p->count ? "" : " (DIFFERENT COUNT)");

	/* The app's first page, as the detail asks for it, for the cost of
	 * adding the whole list after it on the same link. */
	snprintf(path, sizeof(path),
	         "/playlist/v2/playlist/%s?decorate=attributes,length"
	         "&from=0&length=%d", target + 17, SP_PLAYLIST_PAGE);
	st = get(s, path, &r, &ms);
	if (st > 0)
		http_reply_free(&r);
	say("P2 detail page: HTTP %d, %.0f ms\n", st, ms);
}

/* The function the app uses: it must give the list P2 measured. */
static void step_gids(http_session *s, const pass *p)
{
	if (liked)
		return;
	static uint8_t gids[LIST_MAX][16];
	int count = 0, total = 0;
	char err[160];
	double t0 = now_ms();
	int rc = sp_playlist_gids_s(s, net.token, target, LIST_MAX, gids, &count,
	                            &total, err, sizeof(err));
	double ms = now_ms() - t0;
	int agree = 0;
	for (int i = 0; rc == 0 && i < count && i < p->count; i++) {
		uint8_t g[16];
		if (sp_gid_from_id(p->uris[i] + 14, g) && memcmp(g, gids[i], 16) == 0)
			agree++;
	}
	say("P2 sp_playlist_gids_s: rc %d, %d tracks of %d, %.0f ms; %d of %d "
	    "agree\n", rc, count, total, ms, agree, p->count);
	if (rc != 0)
		note("   %s\n", err);
}

/* ------------------------------------------------------------ comparisons */

static bool in_list(const pass *p, const char *uri)
{
	for (int i = 0; i < p->count; i++)
		if (strcmp(p->uris[i], uri) == 0)
			return true;
	return false;
}

static void step_compare_index(const pass *p)
{
	int c = idx ? dl_find_collection(idx, target) : -1;
	if (c < 0) {
		say("P3 not in the downloads index\n");
		return;
	}
	static int order[DL_REFS_MAX];
	int n = dl_collection_tracks(idx, c, order, DL_REFS_MAX);
	int missing = 0, extra = 0;
	for (int i = 0; i < p->count; i++) {
		bool known = false;
		for (int k = 0; k < n && !known; k++)
			known = strcmp(idx->tracks[order[k]].uri, p->uris[i]) == 0;
		if (!known && missing++ < SHOWN)
			note("   on the service only: %s\n", p->uris[i]);
	}
	for (int k = 0; k < n; k++) {
		const char *uri = idx->tracks[order[k]].uri;
		if (!in_list(p, uri) && extra++ < SHOWN)
			note("   in the index only: %s\n", uri);
	}
	say("P3 service %d, index %d (total %d): service only %d, index only "
	    "%d\n", p->count, n, idx->colls[c].total, missing, extra);
}

static void step_open_delete(void)
{
	int t = -1;
	for (int i = 0; idx && i < idx->track_count && t < 0; i++)
		if (idx->tracks[i].state == DL_DONE)
			t = i;
	if (t < 0) {
		say("P4 no downloaded track to copy\n");
		return;
	}
	char src[340], copy[340];
	dl_store_track_path(idx->tracks[t].uri, false, src, sizeof(src));
	data_path("probe_sync_copy.enc", copy, sizeof(copy));
	FILE *in = fopen(src, "rb");
	FILE *out = fopen(copy, "wb");
	static char buf[16384];
	size_t total = 0;
	for (size_t n; in && out && (n = fread(buf, 1, sizeof(buf), in)) > 0; )
		total += fwrite(buf, 1, n, out);
	if (in)
		fclose(in);
	if (out)
		fclose(out);
	if (!in || !out || total < 3 * sizeof(buf)) {
		say("P4 could not copy a download (%u bytes)\n", (unsigned)total);
		remove(copy);
		return;
	}
	FILE *f = fopen(copy, "rb");
	size_t first = f ? fread(buf, 1, sizeof(buf), f) : 0;
	int rc = remove(copy);
	struct stat st;
	bool gone = stat(copy, &st) != 0;
	size_t second = f ? fread(buf, 1, sizeof(buf), f) : 0;
	if (f)
		fseek(f, 0, SEEK_SET);
	size_t again = f ? fread(buf, 1, sizeof(buf), f) : 0;
	if (f)
		fclose(f);
	bool after = stat(copy, &st) != 0;
	say("P4 %u-byte copy: read %u, remove() %d, gone %d; then read %u and "
	    "%u after a seek; gone after close %d\n", (unsigned)total,
	    (unsigned)first, rc, gone, (unsigned)second, (unsigned)again, after);
	if (!after)
		remove(copy);
}

static void compare_passes(const pass *a, const pass *b, const char *what)
{
	say("\n%s:\n", what);
	if (!liked)
		say("   revision %s (%d -> %d bytes), length %d -> %d\n",
		    a->rev_len == b->rev_len &&
		    memcmp(a->revision, b->revision,
		           a->rev_len > 0 ? (size_t)a->rev_len : 0) == 0
		    ? "SAME" : "CHANGED", a->rev_len, b->rev_len, a->length,
		    b->length);
	int added = 0, removed = 0, moved = 0;
	for (int i = 0; i < b->count; i++)
		if (!in_list(a, b->uris[i]) && added++ < SHOWN)
			note("   added %s at %d\n", b->uris[i], i);
	for (int i = 0; i < a->count; i++)
		if (!in_list(b, a->uris[i]) && removed++ < SHOWN)
			note("   removed %s from %d\n", a->uris[i], i);
	/* Moved: the common tracks in another relative order. */
	int last = -1;
	for (int i = 0; i < b->count; i++) {
		int at = -1;
		for (int k = 0; k < a->count && at < 0; k++)
			if (strcmp(a->uris[k], b->uris[i]) == 0)
				at = k;
		if (at < 0)
			continue;
		if (at < last && moved++ < SHOWN)
			note("   moved %s\n", b->uris[i]);
		last = at;
	}
	say("   tracks %d -> %d: added %d, removed %d, out of order %d\n",
	    a->count, b->count, added, removed, moved);
}

/* -------------------------------------------------------------------- main */

int main(int argc, char **argv)
{
	(void)argc;
	gfxInitDefault();
	consoleInit(GFX_TOP, NULL);
	cfg_set_path((argv && argv[0]) ? argv[0] : NULL);
	open_log();

	say("3DS Spotify -- playlist sync probe\n");
	say("built %s\n\n", BUILD_STAMP);

	bool ps = R_SUCCEEDED(psInit());
	if (!ps) {
		say("psInit failed; no entropy source.\n");
		goto hold;
	}
	u32 *soc = memalign(0x1000, SOC_BUFFER);
	if (!soc || R_FAILED(socInit(soc, SOC_BUFFER))) {
		say("socInit failed.\n");
		goto hold;
	}
	int rc = tls_global_init();
	if (rc) {
		char reason[128];
		tls_strerror(rc, reason, sizeof(reason));
		say("tls_global_init: %s\n", reason);
		goto hold;
	}

	load_index();
	if (pick_target() && net_setup()) {
		http_session *s = http_session_open(net.host);
		if (!s) {
			say("no spclient session\n");
		} else {
			step_revision(s, &passes[0]);
			step_list(s, &passes[0]);
			step_gids(s, &passes[0]);
			step_compare_index(&passes[0]);
			step_open_delete();
			say("\nEdit the playlist on another device: add a song, remove "
			    "one, move one. Then A (B skips).\n");
			if (wait_a()) {
				step_revision(s, &passes[1]);
				step_list(s, &passes[1]);
				step_gids(s, &passes[1]);
				compare_passes(&passes[0], &passes[1], "after the edit");
				if (!liked) {
					say("\nNow rename it only. Then A (B skips).\n");
					if (wait_a()) {
						step_revision(s, &passes[2]);
						passes[2].count = passes[1].count;
						memcpy(passes[2].uris, passes[1].uris,
						       sizeof(passes[1].uris));
						compare_passes(&passes[1], &passes[2],
						               "after renaming");
					}
				}
			}
			http_session_close(s);
		}
	}
	memset(&net, 0, sizeof(net));
	free(idx);
	say("\ndone. probe_sync.log in the app folder.\n");

hold:
	say("\nSTART exits.\n");
	while (aptMainLoop()) {
		hidScanInput();
		if (hidKeysDown() & KEY_START)
			break;
		frame();
	}
	if (log_file)
		fclose(log_file);
	tls_global_exit();
	if (ps)
		psExit();
	socExit();
	gfxExit();
	return 0;
}
