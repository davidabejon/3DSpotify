/* The audio engine: it plays the queue (queue.h) from whichever tab is
 * showing, with its sleep timer; the Playing tab (view_player.h) only reads
 * player_snapshot. Main thread only. */
#ifndef PLAYER_H
#define PLAYER_H

#include "artwork.h"
#include "player_logic.h"
#include "session.h"
#include "track.h"
#include "view_player.h"

#include <3ds.h>

#include <stdbool.h>
#include <stdint.h>

/* The playing track's cover. */
extern artwork_state cover_art;

/* The DSP, set up once and kept for the whole run. */
bool audio_open(void);
void player_close_audio(void);

void volume_init(void);
void volume_save(void);
float player_volume(void);
void set_playback_volume(float volume);
void player_set_mono(bool mono);

/* The track at position `pos` of the queue's order. */
void player_play(spotify_session *session, int pos);
void player_toggle(void);
void player_skip(int direction);
void player_previous(void);
void player_seek(int permille);
/* Stops and forgets the track: the session is going away. Waits. */
void player_stop(void);
/* Once per frame, on every tab. */
void player_pump(void);
void player_hold(bool hold);
void headphones_poll(void);

player_info player_snapshot(void);
player_phase player_phase_now(void);
const sp_track *player_track(void);
int player_index(void);
spotify_session *player_session(void);
uint32_t player_position_ms(void);
bool player_held(void);
bool player_paused_or_held(void);
/* The track's network steps are running. */
bool player_preparing(void);
/* A preparation thread is running, a skipped track's included. */
bool player_preparation_running(void);
bool player_busy_preparing(void);
void player_download_state(bool *running, bool *done);
/* The stream of the track playing, when it is `uri`: it has its key. */
const track_stream *player_keyed_stream(const char *uri);
/* A failed track the queue will leave behind: where to, or -1. */
int failure_next(void);
/* A failed track is not left for another one. */
void player_give_up(void);

/* The queue as it was left: its track shown, stopped at `position_ms`. */
void player_restore(spotify_session *session, uint32_t position_ms);
/* Where the track would be taken up again. */
uint32_t player_resume_point(void);
void player_forget_resume(void);
/* The queue lost its track `index`, never the one playing. */
void player_track_removed(int index);

/* The sleep timer (Settings), once per frame for the poll. */
void sleep_timer_set(int option);
void sleep_timer_poll(void);
bool player_sleep_halted(void);
int player_sleep_option(void);
u64 player_sleep_deadline(void);

#endif
