#include "queue.h"

#include "app.h"
#include "cfg3ds.h"
#include "downloads.h"
#include "player.h"
#include "queue_feed.h"
#include "resume_logic.h"
#include "view_detail.h"
#include "view_results.h"

#include <3ds.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The results (SEARCH_LIMIT) or a detail's list, a playlist's loaded pages
 * included (DETAIL_PLAYLIST_MAX, ~1 KB a track). */
sp_track playback_queue[PLAYBACK_QUEUE_MAX];
int playback_queue_count;
/* What plays when: playback_queue's indexes in the order they play, and
 * the position playing (queue_logic.h). The tracks keep their list's
 * order, so shuffling only rewrites this. */
int playback_order[PLAYBACK_QUEUE_MAX];
int queue_pos;
static uint32_t queue_rng;
/* Lists play shuffled: the setting, kept in the config. It applies to a
 * queue that came from a list (an album, an artist, a playlist). */
bool shuffle_on;
/* The player's repeat button, kept in the config. */
queue_repeat repeat_mode;
queue_kind queue_source;
static char queue_playlist[SP_URI_MAX];   /* QUEUE_PLAYLIST: its URI... */
static int queue_next_from;               /* ...and the first item not read */
/* QUEUE_RADIO: the seed is this many tracks before the last; it moves back
 * while batches bring nothing new. */
static int queue_seed_back;
/* Bumped by every new queue, so a load asked for an old one is dropped. */
static unsigned queue_serial;
/* After a load failed, or brought nothing, not again before this. */
static uint64_t queue_retry_at;
#define QUEUE_RETRY_MS 5000
queue_origin queue_from;           /* for its page's header */
/* The queue's page is open on the Playing tab (view_queue.h). */
bool queue_open;
/* What was removed from a radio, which its next batches must not bring
 * back: the latest ones. */
#define QUEUE_GONE_MAX 64
static char queue_gone[QUEUE_GONE_MAX][SP_URI_MAX];
static int queue_gone_count, queue_gone_next;

/* Shuffle, as it was left. */
void shuffle_init(void)
{
	char value[4];
	shuffle_on = cfg_get("shuffle", value, sizeof(value)) &&
	             strcmp(value, "1") == 0;
	view_detail_set_shuffle(shuffle_on);
}

void repeat_init(void)
{
	char value[4];
	if (cfg_get("repeat", value, sizeof(value)) && value[0] >= '0' &&
	    value[0] < '0' + QUEUE_REPEAT_COUNT && !value[1])
		repeat_mode = (queue_repeat)(value[0] - '0');
}

void queue_cycle_repeat(void)
{
	repeat_mode = queue_repeat_next(repeat_mode);
	char kept[2] = { (char)('0' + repeat_mode), '\0' };
	cfg_set_async("repeat", kept);
}

uint32_t queue_random(uint32_t n)
{
	queue_rng ^= (uint32_t)svcGetSystemTick();
	return queue_rng_next(&queue_rng) % n;
}

/* A radio's batch or a playlist's page may still come to the queue's
 * end. */
bool queue_wraps_now(void)
{
	bool more = net_online && queue_source != QUEUE_LIST &&
	            playback_queue_count < PLAYBACK_QUEUE_MAX;
	return queue_wraps(repeat_mode, more);
}

/* Offline: the first position from `pos` (itself included) going
 * `direction` whose track is on the card, or -1. */
int offline_playable(int pos, int direction)
{
	static bool playable[PLAYBACK_QUEUE_MAX];
	static downloads_local local;
	for (int i = 0; i < playback_queue_count; i++)
		playable[i] = downloads_local_track(playback_queue[i].uri, &local);
	secure_clear(&local, sizeof(local));
	return playback_next_playable(pos - direction, playback_queue_count,
	                              direction, playback_order, playable,
	                              queue_wraps_now());
}

/* Makes `count` tracks the queue, a copy, and plays track `index` of it.
 * A list's queue follows the shuffle setting; a radio's does not. A load
 * for the queue before is not wanted any more. */
static void queue_play(spotify_session *session, const sp_track *tracks,
                       int count, int index, queue_kind source)
{
	if (count > PLAYBACK_QUEUE_MAX)
		count = PLAYBACK_QUEUE_MAX;
	if (index < 0 || index >= count)
		return;
	memcpy(playback_queue, tracks, (size_t)count * sizeof(playback_queue[0]));
	playback_queue_count = count;
	queue_source = source;
	queue_seed_back = 0;
	queue_serial++;
	queue_retry_at = 0;
	queue_feed_cancel();
	/* A new queue starts on the player, with nothing removed from it. */
	queue_open = false;
	queue_gone_count = queue_gone_next = 0;
	/* A new queue starts its tracks at their start. */
	player_forget_resume();
	queue_rng ^= (uint32_t)svcGetSystemTick();
	bool shuffled = source != QUEUE_RADIO && shuffle_on;
	/* A new queue: offline, the search for a downloaded track goes on
	 * forwards from the one chosen. */
	queue_pos = -1;
	player_play(session, queue_order_start(playback_order, count, index,
	                                       shuffled, &queue_rng));
}

/* What the list of `doc` is, for a queue made of it. */
queue_origin origin_of(const detail_doc *doc)
{
	bool liked = strcmp(doc->uri, SP_LIKED_URI) == 0;
	queue_origin o = { .kind = ORIGIN_LIST };
	switch (doc->kind) {
	case DETAIL_TRACK:
		return doc->origin;
	case DETAIL_ALBUM:
		o.kind = ORIGIN_ALBUM;
		break;
	case DETAIL_PLAYLIST:
		o.kind = liked ? ORIGIN_LIKED : ORIGIN_PLAYLIST;
		break;
	case DETAIL_ARTIST:
		o.kind = ORIGIN_ARTIST;
		break;
	case DETAIL_DOWNLOADS:
		o.kind = ORIGIN_DOWNLOADS;
		break;
	case DETAIL_OFFLINE_COLLECTION:
		o.kind = doc->offline_album ? ORIGIN_ALBUM
		         : liked ? ORIGIN_LIKED : ORIGIN_PLAYLIST;
		break;
	}
	snprintf(o.name, sizeof(o.name), "%s", doc->title);
	return o;
}

/* A single track, and a radio from it to follow. */
void queue_play_radio(spotify_session *session, const sp_track *track)
{
	queue_from.kind = ORIGIN_RADIO;
	snprintf(queue_from.name, sizeof(queue_from.name), "%s", track->name);
	queue_play(session, track, 1, 0, QUEUE_RADIO);
}

/* A list's tracks from its focused one; a playlist or an album with pages
 * left goes on loading them into the queue (queue_feed.h). */
void queue_play_list(spotify_session *session, const detail_doc *doc)
{
	bool pages = (doc->kind == DETAIL_PLAYLIST || doc->kind == DETAIL_ALBUM) &&
	             doc->more;
	queue_from = origin_of(doc);
	queue_play(session, doc->tracks, doc->count, doc->selected,
	           pages ? QUEUE_PLAYLIST : QUEUE_LIST);
	if (pages) {
		snprintf(queue_playlist, sizeof(queue_playlist), "%s", doc->uri);
		queue_next_from = doc->next_from;
	}
}

/* A list with rows that are not tracks: the downloads, or an artist's
 * sections. Its tracks that can play, from the focused one; collections,
 * releases, headers and what is not downloaded yet stay out. */
void queue_play_rows(spotify_session *session, const detail_doc *doc)
{
	sp_track *list = malloc((size_t)doc->count * sizeof(sp_track));
	if (!list)
		return;
	int n = 0, at = 0;
	for (int i = 0; i < doc->count; i++) {
		const track_row *r = &doc->rows[i];
		if (r->kind != TRACK_ROW_TRACK || r->off)
			continue;
		if (i == doc->selected)
			at = n;
		list[n++] = doc->tracks[i];
	}
	if (n > 0) {
		queue_from = origin_of(doc);
		queue_play(session, list, n, at, QUEUE_LIST);
	}
	free(list);
}

/* What a load brought, onto the end of the queue: in a shuffled list,
 * among the tracks still to play. */
static void queue_take(const queue_feed_result *r)
{
	int n = r->count;
	if (queue_source == QUEUE_RADIO)
		n = queue_drop_uris(
			r->tracks,
			queue_drop_known(playback_queue, playback_queue_count,
			                 r->tracks, n),
			queue_gone, queue_gone_count);
	int room = PLAYBACK_QUEUE_MAX - playback_queue_count;
	if (n > room)
		n = room;
	if (n > 0)
		memcpy(playback_queue + playback_queue_count, r->tracks,
		       (size_t)n * sizeof(playback_queue[0]));
	bool shuffled = queue_source != QUEUE_RADIO && shuffle_on;
	playback_queue_count = queue_order_append(playback_order,
	                                          playback_queue_count, n,
	                                          queue_pos, shuffled, &queue_rng);
	if (queue_source == QUEUE_PLAYLIST) {
		/* An empty page means the end, whatever the total said. */
		queue_next_from += r->items;
		if (r->items <= 0 || queue_next_from >= r->total)
			queue_source = QUEUE_LIST;
	} else if (n == 0) {
		/* All known already: the next batch from an earlier seed, and not
		 * at once. */
		queue_seed_back++;
		queue_retry_at = osGetTime() + QUEUE_RETRY_MS;
	} else {
		queue_seed_back = 0;
	}
}

/* A row of the queue's page: that track plays, the queue going on from it.
 * The one already playing goes on. */
void queue_jump(int track)
{
	int at = queue_position_of(playback_order, playback_queue_count, track);
	if (at < 0 || (at == queue_pos &&
	               (player_phase_now() == PLAYER_PHASE_LOADING ||
	                player_phase_now() == PLAYER_PHASE_PLAYING)))
		return;
	view_results_allow_thumbs(false);
	player_play(player_session(), at);
}

/* A track leaves the queue. Never the one playing. */
void queue_remove(int track)
{
	int at = queue_position_of(playback_order, playback_queue_count, track);
	if (at < 0 || at == queue_pos)
		return;
	if (queue_source == QUEUE_RADIO) {
		snprintf(queue_gone[queue_gone_next], SP_URI_MAX, "%s",
		         playback_queue[track].uri);
		queue_gone_next = (queue_gone_next + 1) % QUEUE_GONE_MAX;
		if (queue_gone_count < QUEUE_GONE_MAX)
			queue_gone_count++;
	}
	queue_order_remove(playback_order, playback_queue_count, at);
	memmove(playback_queue + track, playback_queue + track + 1,
	        (size_t)(playback_queue_count - track - 1) *
	            sizeof(playback_queue[0]));
	playback_queue_count--;
	if (at < queue_pos)
		queue_pos--;
	player_track_removed(track);
}

/* Once per frame: takes what a load brought, and starts the next one the
 * queue needs. Never while a track prepares (STYLES.md 9): a radio's first
 * batch comes once its seed is playing. */
void queue_feed_tick(const spotify_session *session)
{
	queue_feed_result r;
	if (queue_feed_poll(&r) && r.tag == queue_serial) {
		if (r.count < 0)
			queue_retry_at = osGetTime() + QUEUE_RETRY_MS;
		else
			queue_take(&r);
	}
	/* A restored queue grows once it plays. */
	if (!queue_feed_idle() || player_phase_now() == PLAYER_PHASE_IDLE ||
	    player_phase_now() == PLAYER_PHASE_RESTORED || player_preparing() || osGetTime() < queue_retry_at ||
	    playback_queue_count >= PLAYBACK_QUEUE_MAX)
		return;
	bool started = true;
	if (queue_source == QUEUE_PLAYLIST) {
		started = queue_feed_playlist(session->host, session->library_token,
		                              session->username, queue_playlist,
		                              queue_next_from, queue_serial);
	} else if (queue_source == QUEUE_RADIO &&
	           queue_wants_more(queue_pos, playback_queue_count)) {
		int seed = playback_queue_count - 1 - queue_seed_back;
		if (seed < 0)
			seed = 0;
		started = queue_feed_radio(session->host, session->library_token,
		                           playback_queue[seed].uri, queue_serial);
	}
	if (!started)
		queue_retry_at = osGetTime() + QUEUE_RETRY_MS;
}

/* Y in a list: the setting switches and is kept. A list's queue playing
 * now follows at once, from the track playing, which goes on. */
void toggle_shuffle(void)
{
	shuffle_on = !shuffle_on;
	cfg_set_async("shuffle", shuffle_on ? "1" : "0");
	view_detail_set_shuffle(shuffle_on);
	if (queue_source == QUEUE_RADIO || player_phase_now() == PLAYER_PHASE_IDLE)
		return;
	queue_rng ^= (uint32_t)svcGetSystemTick();
	queue_pos = queue_order_reshuffle(playback_order, playback_queue_count,
	                                  queue_pos, shuffle_on, &queue_rng);
}

/* --- The queue as it was left ---------------------------------------------
 *
 * Written as the tabs end and read as they start (resume_logic.h). No audio,
 * key nor more tracks are asked for until the user presses play. */

static void resume_path(char *out, size_t outlen, const char *name)
{
	cfg_dir(out, outlen);
	size_t n = strlen(out);
	snprintf(out + n, outlen - n, "%s", name);
}

void queue_save(void)
{
	if (player_phase_now() == PLAYER_PHASE_IDLE || !player_session() ||
	    !player_session()->username[0] || playback_queue_count <= 0)
		return;
	static resume_header h;
	memset(&h, 0, sizeof(h));
	h.count = playback_queue_count;
	h.pos = queue_pos;
	h.position_ms = player_resume_point();
	h.source = queue_source;
	h.next_from = queue_next_from;
	h.origin_kind = queue_from.kind;
	snprintf(h.origin_name, sizeof(h.origin_name), "%s", queue_from.name);
	snprintf(h.playlist, sizeof(h.playlist), "%s", queue_playlist);
	snprintf(h.username, sizeof(h.username), "%s", player_session()->username);

	char path[320], tmp[320];
	resume_path(path, sizeof(path), "queue.bin");
	resume_path(tmp, sizeof(tmp), "queue.new");
	FILE *f = fopen(tmp, "wb");
	if (!f)
		return;
	bool ok = resume_write(f, &h, playback_order, playback_queue);
	if (fclose(f) != 0)
		ok = false;
	if (ok) {
		/* FAT has no atomic replace. */
		remove(path);
		rename(tmp, path);
	} else {
		remove(tmp);
	}
}

/* The player shows the track where it was left, stopped: play goes on from
 * there. Another account's queue is not shown. */
void queue_restore(spotify_session *session)
{
	if (player_phase_now() != PLAYER_PHASE_IDLE)
		return;
	playback_queue_count = 0;
	char path[320];
	resume_path(path, sizeof(path), "queue.bin");
	FILE *f = fopen(path, "rb");
	if (!f)
		return;
	static resume_header h;
	bool ok = resume_read(f, &h, playback_order, playback_queue,
	                      PLAYBACK_QUEUE_MAX);
	fclose(f);
	if (!ok || strcmp(h.username, session->username) != 0 ||
	    h.source < QUEUE_LIST || h.source > QUEUE_RADIO ||
	    h.origin_kind < ORIGIN_LIST || h.origin_kind > ORIGIN_DOWNLOADS)
		return;
	playback_queue_count = h.count;
	queue_pos = h.pos;
	queue_source = (queue_kind)h.source;
	queue_next_from = h.next_from;
	snprintf(queue_playlist, sizeof(queue_playlist), "%s", h.playlist);
	queue_from.kind = (origin_kind)h.origin_kind;
	snprintf(queue_from.name, sizeof(queue_from.name), "%s", h.origin_name);
	queue_seed_back = 0;
	queue_serial++;
	queue_retry_at = 0;
	queue_gone_count = queue_gone_next = 0;
	queue_open = false;

	player_restore(session, h.position_ms);
}
