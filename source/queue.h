/* The playback queue: the tracks, the order they play in, where they came
 * from and what they grow with; kept on the card between runs. player.h
 * plays it. Main thread only. */
#ifndef QUEUE_H
#define QUEUE_H

#include "details.h"
#include "queue_logic.h"
#include "session.h"
#include "view_queue.h"

#include <stdbool.h>
#include <stdint.h>

/* The results (SEARCH_LIMIT) or a detail's list, a playlist's loaded pages
 * included (DETAIL_PLAYLIST_MAX, ~1 KB a track). */
#define PLAYBACK_QUEUE_MAX DETAIL_PLAYLIST_MAX

/* Where the queue came from, which says what it grows with (queue_feed.h):
 * a list is all there is; a playlist still has pages its detail had not
 * loaded; a radio, started from a single track, asks for more as it runs
 * out. */
typedef enum { QUEUE_LIST, QUEUE_PLAYLIST, QUEUE_RADIO } queue_kind;

extern sp_track playback_queue[PLAYBACK_QUEUE_MAX];
extern int playback_queue_count;
/* What plays when: playback_queue's indexes in the order they play, and
 * the position playing (queue_logic.h). */
extern int playback_order[PLAYBACK_QUEUE_MAX];
extern int queue_pos;
extern queue_kind queue_source;
extern queue_origin queue_from;        /* for its page's header */
/* The queue's page is open on the Playing tab (view_queue.h). */
extern bool queue_open;
extern bool shuffle_on;
extern queue_repeat repeat_mode;

void shuffle_init(void);
void repeat_init(void);
void toggle_shuffle(void);
/* The player's repeat button. */
void queue_cycle_repeat(void);
/* A number below `n` from the queue's random state. */
uint32_t queue_random(uint32_t n);

bool queue_wraps_now(void);
/* Offline: the next position on the card, or -1. */
int offline_playable(int pos, int direction);

void queue_play_radio(spotify_session *session, const sp_track *track);
void queue_play_list(spotify_session *session, const detail_doc *doc);
void queue_play_rows(spotify_session *session, const detail_doc *doc);
/* What the list of `doc` is, for a queue made of it. */
queue_origin origin_of(const detail_doc *doc);
void queue_jump(int track);
void queue_remove(int track);
/* Once per frame, online. */
void queue_feed_tick(const spotify_session *session);

/* As the tabs end, and as they start. */
void queue_save(void);
void queue_restore(spotify_session *session);

#endif
