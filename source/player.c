#include "player.h"

#include "app.h"
#include "audio.h"
#include "cfg3ds.h"
#include "dl_store.h"
#include "downloads.h"
#include "queue.h"
#include "settings_model.h"
#include "status_logic.h"
#include "thumbs.h"
#include "view_settings.h"
#include "view_queue.h"
#include "worker.h"

#include <3ds.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
	track_stream stream;
	int result;
	worker task;
} download_job;

static float playback_volume = 0.7f;
/* The volume, in whole percent, is kept in the config. The bar changes it
 * every frame while dragged, so it is written once, on leaving, with
 * whatever it ended at. */
static int volume_saved_pct = -1;
artwork_state cover_art;
/* Settings: the sleep timer (SETTINGS_SLEEP_*), when a timed one is up
 * (osGetTime), whether its time came while nothing could be paused yet,
 * and whether it stopped the queue at a track's end. */
static int sleep_option = SETTINGS_SLEEP_OFF;
static u64 sleep_deadline;
static bool sleep_due;
static bool sleep_halt;

/* --- Player ------------------------------------------------------------
 *
 * What plays. It is not a screen any more: player_play starts a track,
 * player_pump follows it once per frame from the main loop whichever tab is
 * showing, and the Playing tab (view_player.h) only reads player_snapshot.
 * The sound itself is made on the audio thread (audio.h). A track's network
 * steps (token, access point, audio key) run in a preparation thread that
 * player_pump polls, so the input and the screens keep answering while they
 * take their time. Only a session going away waits for them. */

typedef struct {
	player_phase phase;
	int index;              /* into playback_queue: playback_order[queue_pos] */
	unsigned serial;        /* bumped by every player_play */
	str_id stage;           /* while loading */
	char error[256];        /* when failed */
	/* When failed with one of the app's own messages: shown through tr()
	 * at every frame, so it follows a change of language. STR_COUNT when
	 * `error` is the text itself (a server's, or one with numbers). */
	str_id error_id;
	bool paused;            /* by the user */
	bool held;              /* by the app, while the keyboard is open */
	spotify_session *session;
	/* This track's preparation thread has been started. */
	bool preparing;
} player_engine;

static player_engine player;

/* Tracks that failed one after another, and when the last one did: online,
 * the queue goes on by itself until PLAYER_FAILS_MAX (player_pump). */
static int fail_streak;
static u64 failed_at;
/* A queue left as the app closed starts again at this point of this track:
 * silent until the download gets there. 0: nothing to resume. */
static uint32_t resume_ms;
static char resume_uri[SP_URI_MAX];

/* The volume, as it was left; the default with none kept or a bad one. */
void volume_init(void)
{
	char value[8];
	if (!cfg_get("volume", value, sizeof(value)))
		return;
	char *end;
	long pct = strtol(value, &end, 10);
	if (end == value || *end || pct < 0 || pct > 100)
		return;
	volume_saved_pct = (int)pct;
	playback_volume = pct / 100.0f;
}

/* Writes the volume if it changed. Only as the app closes. */
void volume_save(void)
{
	int pct = (int)(playback_volume * 100.0f + 0.5f);
	if (pct == volume_saved_pct)
		return;
	char value[8];
	snprintf(value, sizeof(value), "%d", pct);
	cfg_set_async("volume", value);
	volume_saved_pct = pct;
}

static void download_worker(void *arg)
{
	download_job *job = arg;
	/* A download plays from the card; the same buffer, chunks and seek. */
	job->result = job->stream.local
	              ? track_stream_load_local(&job->stream, &job->task.stop)
	              : track_stream_download(&job->stream, &job->task.stop);
}

static bool player_seekable(void);

/* A track's network steps, off the main thread: everything that may wait
 * on the network before the first byte of audio. One at a time: a skipped
 * track's preparation is left to finish ("abandoned") and reaped, and the
 * next one only starts after it, so two never touch the session at once. */
typedef struct {
	spotify_session *session;
	sp_track track;          /* a copy: the queue may change meanwhile */
	int format;              /* the file to stream (SP_FMT_OGG_*) */
	/* The track is downloaded: played from the card, with no network. */
	bool local;
	downloads_local local_src;
	track_stream stream;     /* out, taken by the player when it is used */
	char error[256];
	str_id error_id;         /* `error` is this message, or STR_COUNT */
	int rc;                  /* 0, AP_KEY_REFUSED or -1 */
	int key_rc;              /* the key request's own: -1 when not asked */
	int key_code;            /* the refusal's code, when refused */
	volatile str_id stage;   /* what it is doing, for the Playing tab */
	worker task;
} prepare_job;
static prepare_job prep;
#define PREPARE_STACK (64 * 1024)
/* The current track's audio download. Not part of player_stream: its
 * worker holds this address, and a skipped track's download is left to
 * notice `stop` ("abandoned") and reaped later rather than waited for.
 * The next track only starts preparing once it is gone, so there is never
 * more than one, nor two audio buffers at once. */
static download_job dl;

void set_playback_volume(float volume)
{
	if (volume < 0.0f)
		volume = 0.0f;
	if (volume > 1.0f)
		volume = 1.0f;
	playback_volume = volume;
	audio_volume(volume);
}

static void player_stage(str_id stage)
{
	player.stage = stage;
	frame();
}

/* Joins the download (it has returned, or never started) and frees its
 * buffer. */
static void download_reap(void)
{
	worker_join(&dl.task);
	if (dl.stream.data)
		secure_clear(dl.stream.data, dl.stream.len);
	track_stream_free(&dl.stream);
	secure_clear(&dl, sizeof(dl));
}

/* The session is going away: the download must be over. */
static void download_wait(void)
{
	worker_abort(&dl.task);
	while (worker_running(&dl.task) && !dl.task.done && aptMainLoop())
		player_stage(STR_PLAYER_DOWNLOAD_CANCELLING);
	download_reap();
}

static void prepare_worker(void *arg)
{
	prepare_job *job = arg;
	job->key_rc = -1;
	job->error_id = STR_COUNT;
	if (job->local) {
		/* Downloaded: the key is on the card, wrapped, and the file too.
		 * It also saves the data and the access point's handshake when
		 * there is a connection. */
		job->stage = STR_PLAYER_LOCAL_OPENING;
		uint8_t key[16];
		bool opened = dl_store_unwrap_key(job->local_src.salt,
		                                  job->track.uri,
		                                  job->local_src.wrapped, key) &&
		              track_stream_open_local(job->local_src.path, key,
		                                      &job->track,
		                                      job->local_src.format,
		                                      &job->stream, job->error,
		                                      sizeof(job->error)) == 0;
		secure_clear(key, sizeof(key));
		secure_clear(&job->local_src, sizeof(job->local_src));
		if (opened) {
			job->rc = 0;
			return;
		}
		/* A file that went missing, or a key from another console: the
		 * network still has the track. */
		job->error[0] = '\0';
	}
	/* Without a connection there is nowhere else to get it from. */
	if (!job->session->online) {
		job->error_id = STR_ERR_OFFLINE_NOT_DOWNLOADED;
		job->rc = -1;
		return;
	}
	job->stage = STR_AP_AUTHENTICATING;
	ap_session *ap = open_playback_ap(job->session, job->error,
	                                  sizeof(job->error));
	if (!ap) {
		job->rc = -1;
	} else {
		job->stage = STR_PLAYER_AUDIO_KEY;
		char bearer[sizeof(job->session->library_token)];
		session_copy_library_token(job->session, bearer);
		job->rc = track_stream_begin_cached(job->session->host, bearer,
		                                    ap, &job->track, job->format,
		                                    NULL, &job->stream, job->error,
		                                    sizeof(job->error));
		secure_clear(bearer, sizeof(bearer));
		ap_close(ap);
		/* The key counts against the allowance the downloads share. */
		if (job->rc == 0 || job->rc == AP_KEY_REFUSED) {
			job->key_rc = job->rc;
			job->key_code = job->stream.key_refused_code;
		}
	}
}

/* Joins a finished preparation (it costs nothing then) and frees whatever
 * of its result nobody took. */
static void prepare_reap(void)
{
	worker_join(&prep.task);
	downloads_note_player_key(prep.key_rc, prep.key_code);
	track_stream_free(&prep.stream);
	secure_clear(&prep, sizeof(prep));
}

/* The session is going away: the preparation must be over before it is
 * cleared. The only place that waits for it. */
static void prepare_wait(void)
{
	while (worker_running(&prep.task) && !prep.task.done && aptMainLoop())
		player_stage(STR_PLAYER_DOWNLOAD_CANCELLING);
	if (worker_running(&prep.task))
		prepare_reap();
}

/* Frees what the current track holds, in this order, and forgets it. */
static void player_release(void)
{
	/* The audio thread lets go of the stream before it is freed. */
	audio_unload();
	/* A preparation still on the network is not waited for: it is left
	 * to finish and reaped by player_pump. */
	if (worker_running(&prep.task)) {
		if (worker_finished(&prep.task))
			prepare_reap();
		else
			worker_abandon(&prep.task);
	}
	/* Same for the download: asked to stop, it is reaped by player_pump
	 * once its request in flight lets it notice. An abandoned one is not
	 * this track's. */
	if (!dl.task.abandoned) {
		if (worker_running(&dl.task) && !dl.task.done) {
			worker_abandon(&dl.task);
		} else {
			download_reap();
		}
	}
	player.preparing = false;
}

static void player_fail(const char *error)
{
	player_release();
	snprintf(player.error, sizeof(player.error), "%s", error);
	player.error_id = STR_COUNT;
	player.phase = PLAYER_PHASE_FAILED;
	/* A failure without a connection is not left behind once there is one:
	 * nothing would start playing on its own long after. */
	fail_streak = net_online ? fail_streak + 1 : PLAYER_FAILS_MAX;
	failed_at = osGetTime();
}

/* Fails with one of the app's own messages, kept as its id. */
static void player_fail_id(str_id id)
{
	player_fail(tr(id));
	player.error_id = id;
}

const sp_track *player_track(void)
{
	return player.phase == PLAYER_PHASE_IDLE
	       ? NULL : &playback_queue[player.index];
}

/* The DSP is paused by the user or by the app, or silent until the point to
 * resume from has downloaded. */
static void player_apply_pause(void)
{
	audio_pause(player.paused || player.held || resume_ms);
}

/* The player's cover: the list's small one until the large one comes. */
static void cover_request(int index)
{
	artwork_request(&cover_art, playback_queue[index].art_large);
	artwork_set_preview(&cover_art, playback_queue[index].art_small);
}

/* Starts the track at position `pos` of the queue's order: the cover
 * first, then player_pump goes on with the audio once it has arrived.
 * `direction` (-1 or +1) is the way the queue was going. */
static void player_play_towards(spotify_session *session, int pos,
                                int direction)
{
	if (pos < 0 || pos >= playback_queue_count)
		return;
	/* Offline only downloads play: the next one on the card the way the
	 * queue was going, or none (the track asked for says so). */
	bool none = false;
	if (session && !session->online) {
		int found = offline_playable(pos, direction);
		if (found >= 0)
			pos = found;
		else
			none = true;
	}
	int index = playback_order[pos];
	if (strcmp(playback_queue[index].uri, resume_uri) != 0)
		resume_ms = 0;
	player_release();
	player.session = session;
	player.serial++;
	queue_pos = pos;
	player.index = index;
	player.paused = false;
	player.error[0] = '\0';
	player.phase = PLAYER_PHASE_LOADING;
	player.stage = STR_PLAYER_ART_LOADING;
	cover_request(index);
	if (none)
		player_fail_id(STR_ERR_OFFLINE_NOT_DOWNLOADED);
}

/* A track the user asked for: the count of failures starts over. */
void player_play(spotify_session *session, int pos)
{
	fail_streak = 0;
	player_play_towards(session, pos, pos < queue_pos ? -1 : 1);
}

/* Starts the track's preparation thread. Not while a skipped track's is
 * still running, nor a skipped track's download, nor while the thumbnails
 * finish their last request or the downloads their current one (they must
 * not compete with the preparation, STYLES.md 9): it waits, a frame at a
 * time, without blocking. */
static void player_start_prepare(void)
{
	player.stage = STR_PLAYER_AUDIO_PREPARING;
	if (worker_running(&prep.task) || worker_running(&dl.task) ||
	    thumbs_stopping() || downloads_busy())
		return;
	memset(&prep, 0, sizeof(prep));
	prep.session = player.session;
	prep.track = playback_queue[player.index];
	prep.format = stream_format();
	prep.local = downloads_local_track(prep.track.uri, &prep.local_src);
	prep.stage = STR_PLAYER_AUDIO_PREPARING;
	if (!worker_start(&prep.task, prepare_worker, &prep, PREPARE_STACK)) {
		player_fail_id(STR_ERR_DOWNLOAD_THREAD);
		return;
	}
	player.preparing = true;
}

/* Repeating the track, it starts over at its end; a sleep timer due there
 * lets it finish instead. */
static bool loop_wanted(void)
{
	return repeat_mode == QUEUE_REPEAT_TRACK && !sleep_halt && !sleep_due &&
	       sleep_option != SETTINGS_SLEEP_TRACK;
}

/* Once the preparation has finished, takes its stream and sets the audio up.
 * Nothing here waits on the network. */
static void player_begin_audio(void)
{
	char error[256];
	int rc = prep.rc;
	int key_code = prep.key_code;
	str_id error_id = prep.error_id;
	snprintf(error, sizeof(error), "%s", prep.error);
	/* The stream is the player's from here: player_release frees it. */
	dl.stream = prep.stream;
	memset(&prep.stream, 0, sizeof(prep.stream));
	prepare_reap();
	if (rc != 0) {
		/* 0x0001: Spotify withholds every key from some accounts, newer
		 * ones apparently (librespot#1649). Said plainly, not as a code. */
		if (rc == AP_KEY_REFUSED && key_code == AP_KEY_REFUSED_ACCOUNT_CODE)
			player_fail_id(STR_ERR_KEY_REFUSED_ACCOUNT);
		else if (error_id != STR_COUNT)
			player_fail_id(error_id);
		else if (error[0])
			player_fail(error);
		else
			player_fail_id(rc == AP_KEY_REFUSED ? STR_ERR_KEY_REFUSED
			                                    : STR_ERR_AP_SESSION);
		return;
	}

	if (!audio_open()) {
		player_fail_id(STR_ERR_NDSP);
		return;
	}
	if (!audio_alloc()) {
		player_fail_id(STR_ERR_AUDIO_MEMORY);
		return;
	}
	if (!worker_start(&dl.task, download_worker, &dl, 32 * 1024)) {
		player_fail_id(STR_ERR_DOWNLOAD_THREAD);
		return;
	}
	const sp_track *track = player_track();
	audio_params params = {
		.stream = &dl.stream,
		.download = &dl.task,
		.duration_ms = track->duration_ms > 0
		               ? (uint32_t)track->duration_ms : 0,
		.resume_ms = resume_ms,
		.paused = player.paused || player.held,
		.loop = loop_wanted(),
		.volume = playback_volume,
	};
	audio_start(&params);
	player.phase = PLAYER_PHASE_PLAYING;
}

void player_seek(int permille)
{
	if (player_seekable())
		audio_seek(permille);
}

/* The sleep timer has run out: off in Settings, and a bubble on the tabs. */
static void sleep_timer_done(void)
{
	sleep_option = SETTINGS_SLEEP_OFF;
	sleep_due = false;
	view_settings_set_value(SETTINGS_ID_SLEEP_TIMER, SETTINGS_SLEEP_OFF);
	tabs_notice(STR_SETTINGS_SLEEP_DONE, true);
}

/* At a track's end: the queue waits there, and the console may sleep. */
static void sleep_stop_queue(void)
{
	sleep_halt = true;
	sleep_timer_done();
}

/* The queue goes on by itself: paused stays paused (the headphones came
 * out). */
static void player_advance(int pos)
{
	bool paused = player.paused;
	player_play_towards(player.session, pos, 1);
	player.paused = paused;
}

/* A failed track the queue will leave behind: where to, or -1. */
int failure_next(void)
{
	if (player.phase != PLAYER_PHASE_FAILED ||
	    sleep_option == SETTINGS_SLEEP_TRACK ||
	    !player_failure_skips(net_online, fail_streak))
		return -1;
	return queue_step_wrap(queue_pos, playback_queue_count, 1,
	                       queue_wraps_now());
}

/* The audio thread gave up: its message, with what goes in it. */
static void player_audio_failed(const audio_status *audio)
{
	if (audio->error != STR_ERR_VORBIS_CHANNELS_FMT &&
	    audio->error != STR_ERR_VORBIS_OPEN_FMT &&
	    audio->error != STR_ERR_DOWNLOAD_FAILED_FMT) {
		player_fail_id(audio->error);
		return;
	}
	char error[256];
	if (audio->error == STR_ERR_DOWNLOAD_FAILED_FMT)
		snprintf(error, sizeof(error), tr(audio->error), dl.stream.dl_err);
	else
		snprintf(error, sizeof(error), tr(audio->error), audio->error_code);
	player_fail(error);
}

/* What the audio thread has got to since the last frame. */
static void player_follow_audio(void)
{
	audio_status audio = audio_read();
	/* Audio is coming out: whatever failed before is behind. */
	if (audio.sounded)
		fail_streak = 0;
	if (audio.end == AUDIO_FINISHED) {
		player_release();
		player.phase = PLAYER_PHASE_FINISHED;
		return;
	}
	if (audio.end == AUDIO_FAILED) {
		player_audio_failed(&audio);
		return;
	}
	audio_loop(loop_wanted());
	/* There, at the point to resume from: it can sound. */
	if (resume_ms && !audio.resume_pending) {
		resume_ms = 0;
		player_apply_pause();
	}
}

/* Once per frame from the main loop, on every tab: reaps, starts the next
 * track, and takes note of how the one playing goes. */
void player_pump(void)
{
	/* A skipped track's preparation or download that has finished: nobody
	 * wants it. */
	if (prep.task.abandoned && worker_finished(&prep.task))
		prepare_reap();
	if (dl.task.abandoned && worker_finished(&dl.task))
		download_reap();
	if (player.phase == PLAYER_PHASE_LOADING) {
		if (artwork_pending(&cover_art))
			return;
		if (!player.preparing) {
			player_start_prepare();
		} else if (!prep.task.abandoned) {
			player.stage = prep.stage;
			if (worker_finished(&prep.task))
				player_begin_audio();
		}
		return;
	}
	if (player.phase == PLAYER_PHASE_FINISHED) {
		/* The sleep timer set to the end of the track stops here. */
		if (sleep_option == SETTINGS_SLEEP_TRACK || sleep_due)
			sleep_stop_queue();
		if (sleep_halt)
			return;
		/* The next track follows on its own. At the end of the queue the
		 * player waits: a radio's next batch, once it comes, starts it. */
		int next = queue_after_end(queue_pos, playback_queue_count,
		                           repeat_mode, queue_wraps_now());
		if (next >= 0)
			player_advance(next);
		return;
	}
	/* A failed track is left after a moment to read why. Not offline, nor
	 * after PLAYER_FAILS_MAX in a row: that would run through the queue. */
	if (player.phase == PLAYER_PHASE_FAILED) {
		int next = failure_next();
		if (next >= 0 && osGetTime() - failed_at >= PLAYER_FAIL_SHOW_MS)
			player_advance(next);
		return;
	}
	if (player.phase == PLAYER_PHASE_PLAYING)
		player_follow_audio();
}

/* A or the middle button: pause and resume, play the track again once it
 * has finished or failed, or start the one restored. */
void player_toggle(void)
{
	/* Still on its way to the point to resume from: as while loading. */
	if (resume_ms && player.phase == PLAYER_PHASE_PLAYING)
		return;
	if (player.phase == PLAYER_PHASE_PLAYING) {
		player.paused = !player.paused;
		player_apply_pause();
	} else if (player.phase == PLAYER_PHASE_FINISHED ||
	           player.phase == PLAYER_PHASE_FAILED ||
	           player.phase == PLAYER_PHASE_RESTORED) {
		player_play(player.session, queue_pos);
	}
}

void player_skip(int direction)
{
	int next = queue_step_wrap(queue_pos, playback_queue_count, direction,
	                           queue_wraps_now());
	if (next < 0)
		return;
	fail_streak = 0;
	player_play_towards(player.session, next, direction);
}

/* The track can move to another point: playing, with its length known and
 * its whole file downloaded. */
static bool player_seekable(void)
{
	const sp_track *track = player_track();
	return player.phase == PLAYER_PHASE_PLAYING && audio_read().decoder_open &&
	       !dl.task.abandoned && dl.stream.dl_done &&
	       dl.stream.len > SPOTIFY_OGG_HEADER && track &&
	       track->duration_ms > 0;
}

/* "Previous": a few seconds in, the track starts over, from memory. */
void player_previous(void)
{
	if (player_prev_restarts(player_seekable(), player_position_ms())) {
		resume_ms = 0;
		audio_rewind();
		player_apply_pause();
		return;
	}
	player_skip(-1);
}

/* The headphones came out: what plays, or is about to, waits rather than
 * sound through the speakers. */
void headphones_poll(void)
{
	static bool plugged;
	bool now = osIsHeadsetConnected();
	if (plugged && !now && player.phase != PLAYER_PHASE_IDLE &&
	    player.phase != PLAYER_PHASE_RESTORED && !player.paused) {
		player.paused = true;
		player_apply_pause();
	}
	plugged = now;
}

/* The keyboard is an applet that takes the console's sound away while it is
 * open: the track pauses, so none of it goes unheard. */
void player_hold(bool hold)
{
	player.held = hold;
	player_apply_pause();
}

/* Stops the track and forgets it: the session is going away. */
void player_stop(void)
{
	player_release();
	prepare_wait();
	download_wait();
	player.phase = PLAYER_PHASE_IDLE;
	player.error[0] = '\0';
	resume_ms = 0;
	fail_streak = 0;
	queue_open = false;
}

/* The track's network steps are running (token, access point, audio key):
 * the thumbnails wait (STYLES.md 9). During the audio download itself they
 * go on: a 64 px cover is a few KB next to megabytes of audio, and the
 * list would otherwise stay empty for the whole download. */
bool player_preparing(void)
{
	return player.phase == PLAYER_PHASE_LOADING;
}

uint32_t player_position_ms(void)
{
	/* Where it will start from, while it is on its way there. */
	if (resume_ms && (player.phase == PLAYER_PHASE_RESTORED ||
	                  player.phase == PLAYER_PHASE_LOADING ||
	                  player.phase == PLAYER_PHASE_PLAYING))
		return resume_ms;
	if (player.phase != PLAYER_PHASE_PLAYING)
		return 0;
	return audio_read().position_ms;
}

player_info player_snapshot(void)
{
	const sp_track *track = player_track();
	/* An abandoned download is the skipped track's, not this one's. */
	const download_job *job = dl.task.abandoned ? NULL : &dl;
	/* What is there from where the decoder reads: after a seek ahead, the
	 * bar shows how far the audio can go on, not the holes behind. */
	size_t ahead = job ? track_stream_available(&job->stream,
	                                            audio_read().source_pos) : 0;
	unsigned percent = job && job->stream.total
	                   ? (unsigned)((unsigned long long)ahead * 100 /
	                                job->stream.total) : 0;
	if ((job && job->task.done && job->stream.dl_done) ||
	    player.phase == PLAYER_PHASE_FINISHED)
		percent = 100;
	unsigned duration = track && track->duration_ms > 0
	                    ? (unsigned)track->duration_ms / 1000 : 0;
	/* Where the track is in the downloads, for its icon and X. */
	dl_state dl_now = DL_QUEUED;
	bool dl_alone = false;
	int dl_pct = 0;
	bool dl_known = track && downloads_track_state(track->uri, &dl_now,
	                                               &dl_pct, &dl_alone);
	uint32_t position = player_position_ms();
	bool restarts = player_prev_restarts(player_seekable(), position);
	player_info info = {
		.phase = player.phase,
		.track = track,
		.serial = player.serial,
		.index = queue_pos,
		.count = playback_queue_count,
		.has_prev = restarts ||
		            queue_step_wrap(queue_pos, playback_queue_count, -1,
		                            queue_wraps_now()) >= 0,
		.has_next = queue_step_wrap(queue_pos, playback_queue_count, 1,
		                            queue_wraps_now()) >= 0,
		.shuffle = shuffle_on,
		.shuffle_usable = queue_source != QUEUE_RADIO,
		.repeat = repeat_mode,
		.stage = player.stage,
		.paused = player.paused,
		.elapsed_s = position / 1000,
		.duration_s = duration,
		.download_pct = percent > 100 ? 100 : percent,
		.volume_pct = (unsigned)(playback_volume * 100.0f + 0.5f),
		.seekable = player_seekable(),
		.error = player.error_id != STR_COUNT ? tr(player.error_id)
		                                      : player.error,
		.saved = dl_track_button(dl_known, dl_now, dl_alone, false),
		.saved_pct = dl_pct,
		.offline = !net_online,
	};
	/* A resumed track makes no sound until it gets to its point: it shows
	 * as loading until then. */
	if (resume_ms && player.phase == PLAYER_PHASE_PLAYING) {
		info.phase = PLAYER_PHASE_LOADING;
		info.stage = STR_PLAYER_RESUMING;
	}
	return info;
}

/* The sleep timer from Settings: a time counts from now. */
void sleep_timer_set(int option)
{
	static const int minutes[SETTINGS_SLEEP_COUNT] = {
		[SETTINGS_SLEEP_15] = 15,
		[SETTINGS_SLEEP_30] = 30,
		[SETTINGS_SLEEP_60] = 60,
	};
	if (option < 0 || option >= SETTINGS_SLEEP_COUNT)
		option = SETTINGS_SLEEP_OFF;
	sleep_option = option;
	sleep_due = false;
	sleep_deadline = osGetTime() + (u64)minutes[option] * 60 * 1000;
	view_settings_set_value(SETTINGS_ID_SLEEP_TIMER, option);
}

/* Once per frame: when the time is up, what plays pauses (as soon as it
 * plays, if it was still loading), and a finished track stops the queue
 * there. Paused, the console sleeps with the lid shut (power_poll). The
 * time left shows on the row, by the minute. */
void sleep_timer_poll(void)
{
	if (player.phase != PLAYER_PHASE_FINISHED)
		sleep_halt = false;
	bool timed = sleep_option != SETTINGS_SLEEP_OFF &&
	             sleep_option != SETTINGS_SLEEP_TRACK;
	u64 now = osGetTime();
	if (timed && now >= sleep_deadline) {
		sleep_option = SETTINGS_SLEEP_OFF;
		view_settings_set_value(SETTINGS_ID_SLEEP_TIMER, SETTINGS_SLEEP_OFF);
		sleep_due = true;
		timed = false;
	}
	if (sleep_due) {
		/* A failed track is not left for another one now. */
		if (player.phase == PLAYER_PHASE_FAILED)
			fail_streak = PLAYER_FAILS_MAX;
		if (player.phase == PLAYER_PHASE_PLAYING) {
			if (!player.paused) {
				player.paused = true;
				player_apply_pause();
			}
			sleep_timer_done();
		} else if (player.phase == PLAYER_PHASE_FINISHED) {
			sleep_stop_queue();
		} else if (player.phase != PLAYER_PHASE_LOADING) {
			sleep_timer_done();
		}
	}
	char left[32] = "";
	if (timed) {
		snprintf(left, sizeof(left), tr(STR_SETTINGS_SLEEP_LEFT_FMT),
		         status_minutes_left(sleep_deadline, now));
	}
	view_settings_set_summary(SETTINGS_ID_SLEEP_TIMER, left);
}

player_phase player_phase_now(void)
{
	return player.phase;
}

spotify_session *player_session(void)
{
	return player.session;
}

float player_volume(void)
{
	return playback_volume;
}

void player_set_mono(bool mono)
{
	audio_set_mono(mono);
}

bool player_paused_or_held(void)
{
	return player.paused || player.held;
}

bool player_preparation_running(void)
{
	return worker_running(&prep.task);
}

bool player_busy_preparing(void)
{
	return worker_running(&prep.task) || player_preparing();
}

void player_download_state(bool *running, bool *done)
{
	*running = worker_running(&dl.task);
	*done = dl.task.done;
}

const track_stream *player_keyed_stream(const char *uri)
{
	const sp_track *playing = player_track();
	const track_stream *ts = &dl.stream;
	return playing && strcmp(playing->uri, uri) == 0 &&
	       player.phase == PLAYER_PHASE_PLAYING && !dl.task.abandoned &&
	       strcmp(ts->meta.uri, uri) == 0 ? ts : NULL;
}

uint32_t player_resume_point(void)
{
	return player.phase == PLAYER_PHASE_FAILED ? resume_ms
	                                           : player_position_ms();
}

void player_restore(spotify_session *session, uint32_t position_ms)
{
	player.session = session;
	player.index = playback_order[queue_pos];
	player.serial++;
	player.paused = false;
	player.error[0] = '\0';
	player.phase = PLAYER_PHASE_RESTORED;
	const sp_track *track = &playback_queue[player.index];
	resume_ms = position_ms < (uint32_t)track->duration_ms ? position_ms : 0;
	snprintf(resume_uri, sizeof(resume_uri), "%s", track->uri);
	cover_request(player.index);
}

void player_forget_resume(void)
{
	resume_ms = 0;
}

int player_index(void)
{
	return player.index;
}

void player_track_removed(int index)
{
	if (index < player.index)
		player.index--;
}

void player_give_up(void)
{
	if (player.phase == PLAYER_PHASE_FAILED)
		fail_streak = PLAYER_FAILS_MAX;
}

bool player_sleep_halted(void)
{
	return sleep_halt;
}

int player_sleep_option(void)
{
	return sleep_option;
}

u64 player_sleep_deadline(void)
{
	return sleep_deadline;
}
