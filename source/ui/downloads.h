/* Downloads: the engine that keeps tracks on the SD card for later.
 *
 * The main thread owns the index (downloads_logic.h), the queue, the model
 * of the audio key allowance and every decision; one worker at a time does
 * the slow part of one job: a track (its key, then its file, then a check),
 * or an album or playlist resolved into tracks. The worker's job is a
 * global, never on a thread's stack, and the token it carries is cleared
 * when it is reaped.
 *
 * What a download keeps from the player (STYLES.md 9): while the player is
 * preparing a track or still downloading the one that plays, the engine
 * stops its request and starts none, and the player waits for the engine
 * to be quiet before preparing. A stopped download resumes from its .part
 * and, once its key came, without asking for another.
 *
 * Main thread only. */
#ifndef DOWNLOADS_H
#define DOWNLOADS_H

#include "ap3ds.h"
#include "downloads_logic.h"
#include "lang.h"
#include "spclient.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Logs in to an access point for an audio key: main.c's, which shares the
 * session (and its OAuth renewal) with the player. Called from the worker. */
typedef ap_session *(*downloads_ap_fn)(char *err, size_t errlen);

/* At start-up, after psInit: reads the index in the background. */
void downloads_init(void);
/* Closing: the last changes reach the card. */
void downloads_exit(void);

/* With a session: what the worker needs to reach Spotify. Copied. */
void downloads_start(const char *host, const char *token,
                     const char *username, downloads_ap_fn open_ap);
/* The session's token was renewed: what starts from here on carries it. */
void downloads_set_token(const char *token);
/* The connection went: stops the worker and forgets the session without
 * waiting. The request in flight ends by itself and downloads_poll reaps
 * it; nothing else starts until then. The queue stays. */
void downloads_stop(void);
/* Leaving the tabs (with the TLS abort on, before thumbs_wait): the same,
 * and waits for the worker. */
void downloads_stop_wait(void);

/* Once per frame, after the player: reaps a finished job, starts the next
 * one when it may. `player_busy` is dl_player_busy's. True when the index
 * changed. */
bool downloads_poll(bool player_busy);
/* Something the user must hear about the index (it could not be saved, or
 * it was damaged), once; STR_COUNT when there is nothing. */
str_id downloads_take_notice(void);
/* A track is being downloaded: the player waits for it before preparing. */
bool downloads_busy(void);
/* The player asked for an audio key (`rc` 0, AP_KEY_REFUSED or -1 when it
 * never got that far): it counts against the same allowance. */
void downloads_note_player_key(int rc, int refused_code);

/* Queues a track the user asked for. Returns what to tell them:
 * STR_DL_ADDED or STR_DL_ALREADY when it is (or was) in, or why not:
 * STR_DL_NOT_READY (the index is loading, or there is no session),
 * STR_DL_UNREADABLE, STR_DL_OTHER_ACCOUNT, STR_DL_FULL. */
str_id downloads_add_track(const sp_track *t);
/* The same for the track that plays, with the key the player already has:
 * no key is asked for again. */
str_id downloads_add_track_keyed(const sp_track *t, const uint8_t key[16],
                                 const uint8_t file_id[20], int format);
/* Queues an album or a playlist (SP_LIKED_URI too): resolved into its
 * tracks in the background, then each queued. `name` and `art` show until
 * it is resolved. Returns what to tell the user, as downloads_add_track
 * (STR_DL_FULL when too many wait to be resolved). */
str_id downloads_add_collection(dl_coll_kind kind, const char *uri,
                              const char *name, const char *art);

/* "Sync" on an album or playlist on the card, to leave it as the service
 * lists it now. With `keep` (the list as its check read it, `n` gids, in
 * its order; details_sync_gids), the tracks no longer in it leave the
 * collection at once -- and the card, unless something else wants them;
 * one queued or downloading is cancelled; `spare`'s file (the track that
 * plays, may be NULL) waits for the sweep at the next start -- and the
 * rest takes its order; `*pruned` gets how many left. Then its failed
 * tracks go back to the queue and, if it lacks any track, it is resolved
 * again, as when it was first downloaded but naming only those: added in
 * their place, except the ones the user deleted from it, and those the
 * service will not name left out (downloads_logic.h). STR_DL_SYNCING when
 * something was queued, STR_DL_SYNC_PRUNED_FMT (with `*pruned`) when it
 * only deleted, or as downloads_add_collection. */
str_id downloads_sync_collection(dl_coll_kind kind, const char *uri,
                                 const char *name, const char *art,
                                 const uint8_t (*keep)[16], int n,
                                 const char *spare, int *pruned);

/* What the player needs to play a download from the card, instead of the
 * network: the file, its key as stored (wrapped) and the salt that opens
 * it, and the format. A copy, so the preparation thread can use it. */
typedef struct {
	char    path[340];
	uint8_t wrapped[DL_WRAPPED_LEN];
	uint8_t salt[DL_SALT_LEN];
	int     format;
} downloads_local;

/* True when `uri` is downloaded whole, with `out` filled. */
bool downloads_local_track(const char *uri, downloads_local *out);

/* Where a track is: false when it is not in the index. `pct` is the
 * download's progress while DL_ACTIVE; `standalone`, whether the user
 * asked for it on its own (rather than with an album or playlist). Either
 * may be NULL. */
bool downloads_track_state(const char *uri, dl_state *state, int *pct,
                           bool *standalone);
/* An album or a playlist: `pending` while it waits to be resolved into
 * tracks (the first time, or again for a sync); `done` of the `count`
 * tracks the index holds for it are on the card, and `waiting` are queued
 * or downloading. Returns whether it is in the index: `pending` may be
 * true either way. */
bool downloads_collection_state(const char *uri, bool *pending, int *done,
                                int *count, int *waiting);
/* The index, NULL while loading, unreadable, or another account's. */
const dl_index *downloads_index(void);
/* Bumped on every change, as home_feed_generation. */
unsigned downloads_generation(void);

/* A queued or downloading track or collection out of the queue, and its
 * files with it (the same as removing it). */
void downloads_cancel(const char *uri);
/* A failed track back in the queue. */
void downloads_retry(const char *uri);
/* A track or a collection off the card. A track a collection still holds
 * stays for it. */
void downloads_remove(const char *uri);
/* Whether the downloaded album or playlist `coll_uri` holds the track. */
bool downloads_track_in_collection(const char *coll_uri,
                                   const char *track_uri);
/* A track out of one album's or playlist's download: that collection
 * leaves it out from now on, also when synced (downloads_logic.h), until
 * the whole download is deleted. Its file goes unless something else
 * wants the track; `spare` (the track that plays, may be NULL) keeps its
 * file until the sweep at the next start. */
void downloads_remove_from_collection(const char *coll_uri,
                                      const char *track_uri,
                                      const char *spare);
void downloads_set_paused(bool paused);
/* The file (SP_FMT_OGG_*) the downloads that start from now on ask for;
 * what is already on the card stays as it is. */
void downloads_set_format(int format);
bool downloads_paused(void);
/* The queue stopped because the card is full. */
bool downloads_sd_full(void);
/* Whether there is a session to download with. */
bool downloads_online(void);

/* For the manager: the albums and playlists waiting to be resolved into
 * tracks, and the `i`th of them (the strings are the engine's, valid until
 * the next downloads_poll). */
int downloads_pending_count(void);
bool downloads_pending_info(int i, const char **uri, const char **name,
                            const char **art, dl_coll_kind *kind);
/* Tracks queued or downloading, and collections waiting to be resolved:
 * the count on the Settings button. Counted again only when the
 * generation changes. */
int downloads_waiting(void);
/* The SD card's free space, for the manager: asked in the background
 * (the card can take seconds to answer while a download writes to it),
 * and the last answer read without waiting. False until one came. */
void downloads_refresh_free(void);
bool downloads_free_bytes(uint64_t *bytes);
/* The share of the track downloading now, 0 when none is. */
int downloads_active_share(void);
/* A downloaded track as the lists and the detail views take it. */
void downloads_track_to_sp(const dl_track *d, sp_track *s);

/* A line in downloads.log, for what other modules do with the downloads
 * (a playlist's sync check). URIs and numbers only, never a token. */
void downloads_log(const char *fmt, ...)
	__attribute__((format(printf, 1, 2)));

#endif
