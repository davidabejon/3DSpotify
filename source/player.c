#include "player.h"

#include "app.h"
#include "cfg3ds.h"
#include "dl_store.h"
#include "downloads.h"
#include "queue.h"
#include "resume_logic.h"
#include "settings_model.h"
#include "status_logic.h"
#include "thumbs.h"
#include "view_settings.h"
#include "view_queue.h"
#include "worker.h"
#include "stb_vorbis.h"

#include <3ds.h>

#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 8 x 2048 frames is ~370 ms of audio at 44.1 kHz: enough cushion for the
 * decoder to ride out a burst of TLS work in the download thread. */
#define PLAYER_WAVE_BUFFERS 8
#define PLAYER_FRAMES_PER_BUFFER 2048
#define PLAYER_INPUT_CAPACITY (128 * 1024)
/* Decoding steps per frame at most, so input and drawing stay responsive
 * even if the DSP keeps taking buffers. */
#define PLAYER_PUMP_MAX_STEPS 256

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
/* Mono sound: both speakers play the same mix (Settings). */
static bool sound_mono;
/* Settings: the sleep timer (SETTINGS_SLEEP_*), when a timed one is up
 * (osGetTime), whether its time came while nothing could be paused yet,
 * and whether it stopped the queue at a track's end. */
static int sleep_option = SETTINGS_SLEEP_OFF;
static u64 sleep_deadline;
static bool sleep_due;
static bool sleep_halt;

/* --- Player ------------------------------------------------------------
 *
 * The audio engine. It is not a screen any more: player_play starts a
 * track, player_pump keeps the DSP fed once per frame from the main loop
 * whichever tab is showing, and the Playing tab (view_player.h) only reads
 * player_snapshot. A track's network steps (token, access point, audio
 * key) run in a preparation thread that player_pump polls, so the input
 * and the screens keep answering while they take their time. Only a
 * session going away waits for them. */

/* Everything one track holds; zeroed between tracks. */
typedef struct {
	ndspWaveBuf waves[PLAYER_WAVE_BUFFERS];
	bool wave_submitted[PLAYER_WAVE_BUFFERS];
	uint8_t *input;
	int16_t *audio;
	bool ndsp_ready;
	stb_vorbis *decoder;
	bool decoder_open;
	bool eof;
	bool final_wave_submitted;
	size_t input_len;
	size_t source_pos;
	size_t pcm_frames;
	size_t total_audio_frames;
	size_t completed_audio_frames;
	size_t displayed_played_frames;
	int16_t pcm[PLAYER_FRAMES_PER_BUFFER * 2];
	float **decoded;
	int decoded_samples;
	int decoded_offset;
	stb_vorbis_info info;
	/* This track's preparation thread has been started. */
	bool preparing;
	/* After a seek: the clock shows `seek_frame`, the sample asked for,
	 * until the decoder finds a page and knows where it really is; the
	 * frames it decoded since the seek, to work that out; the byte the
	 * decoder was sent to, and whether that was already corrected once. */
	bool seek_sync;
	long long seek_frame;
	long long seek_decoded;
	size_t seek_byte;
	bool seek_refined;
} player_stream;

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
	player_stream s;
} player_engine;

static player_engine player;

/* Tracks that failed one after another, and when the last one did: online,
 * the queue goes on by itself until PLAYER_FAILS_MAX (player_pump). */
static int fail_streak;
static u64 failed_at;
/* A queue left as the app closed starts again at this point of this track:
 * silent until the whole file is in, which a seek needs. 0: nothing to
 * resume. */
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

/* The DSP is set up once and kept for the whole run: starting it again for
 * every track meant starting it with the lid already shut whenever the
 * user closed it during loading, and then the track never sounded. */
static bool ndsp_up;

/* The DSP mixes both channels into each speaker when mono. */
void apply_sound_mode(void)
{
	if (ndsp_up)
		ndspSetOutputMode(sound_mono ? NDSP_OUTPUT_MONO
		                             : NDSP_OUTPUT_STEREO);
}

bool audio_open(void)
{
	if (!ndsp_up)
		ndsp_up = R_SUCCEEDED(ndspInit());
	return ndsp_up;
}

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
	if (!player.s.ndsp_ready)
		return;
	float mix[12] = {0};
	mix[0] = mix[1] = playback_volume;
	ndspChnSetMix(0, mix);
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
	player_stream *s = &player.s;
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
	if (s->decoder)
		stb_vorbis_close(s->decoder);
	if (s->ndsp_ready) {
		/* The DSP stays up for the next track; only the channel goes. */
		ndspChnWaveBufClear(0);
		ndspChnReset(0);
	}
	if (s->input) {
		secure_clear(s->input, PLAYER_INPUT_CAPACITY);
		free(s->input);
	}
	if (s->audio)
		linearFree(s->audio);
	secure_clear(s, sizeof(*s));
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
	if (player.s.ndsp_ready)
		ndspChnSetPaused(0, player.paused || player.held || resume_ms);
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
	player.s.preparing = true;
}

/* Once the preparation has finished, takes its stream and sets the audio up.
 * Nothing here waits on the network. */
static void player_begin_audio(void)
{
	player_stream *s = &player.s;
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
	s->ndsp_ready = true;
	ndspChnSetPaused(0, false);

	s->input = malloc(PLAYER_INPUT_CAPACITY);
	s->audio = linearAlloc(PLAYER_FRAMES_PER_BUFFER * 4 * PLAYER_WAVE_BUFFERS);
	if (!s->input || !s->audio) {
		player_fail_id(STR_ERR_AUDIO_MEMORY);
		return;
	}
	for (int i = 0; i < PLAYER_WAVE_BUFFERS; i++) {
		s->waves[i].data_vaddr = (uint8_t *)s->audio +
		                         i * PLAYER_FRAMES_PER_BUFFER * 4;
		s->waves[i].nsamples = PLAYER_FRAMES_PER_BUFFER;
		s->waves[i].status = NDSP_WBUF_DONE;
	}

	s->source_pos = SPOTIFY_OGG_HEADER;

	if (!worker_start(&dl.task, download_worker, &dl, 32 * 1024)) {
		player_fail_id(STR_ERR_DOWNLOAD_THREAD);
		return;
	}

	apply_sound_mode();
	ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
	ndspChnSetFormat(0, NDSP_FORMAT_STEREO_PCM16);
	set_playback_volume(playback_volume);
	player_apply_pause();
	player.phase = PLAYER_PHASE_PLAYING;
}

static int free_wave_index(ndspWaveBuf waves[PLAYER_WAVE_BUFFERS])
{
	for (int i = 0; i < PLAYER_WAVE_BUFFERS; i++)
		if (waves[i].status == NDSP_WBUF_DONE ||
		    waves[i].status == NDSP_WBUF_FREE)
			return i;
	return -1;
}

static void submit_wave(ndspWaveBuf *wave, size_t frames)
{
	wave->nsamples = (u32)frames;
	DSP_FlushDataCache(wave->data_vaddr,
	                   PLAYER_FRAMES_PER_BUFFER * 4);
	ndspChnWaveBufAdd(0, wave);
}

/* Queues the PCM gathered so far in wave buffer `index`. */
static void submit_pcm(int index)
{
	player_stream *s = &player.s;
	s->waves[index].data_pcm16 =
		(int16_t *)((uint8_t *)s->audio +
		index * PLAYER_FRAMES_PER_BUFFER * 4);
	memcpy(s->waves[index].data_pcm16, s->pcm, s->pcm_frames * 4);
	submit_wave(&s->waves[index], s->pcm_frames);
	s->wave_submitted[index] = true;
	/* Audio is coming out: whatever failed before is behind. */
	fail_streak = 0;
	s->total_audio_frames += s->pcm_frames;
	s->pcm_frames = 0;
}

typedef enum {
	PUMP_AGAIN,   /* made progress: go on in this frame */
	PUMP_YIELD,   /* the DSP is full or the download is behind */
	PUMP_END      /* finished or failed: player.phase says which */
} pump_step;

/* Repeating the track: it is all here already, so it starts over from
 * memory, with no key nor download to ask for again. The decoder is closed
 * and pump_once opens a new one at the file's start. */
static void player_rewind(void)
{
	player_stream *s = &player.s;
	stb_vorbis_close(s->decoder);
	s->decoder = NULL;
	s->decoder_open = false;
	ndspChnWaveBufClear(0);
	for (int i = 0; i < PLAYER_WAVE_BUFFERS; i++) {
		s->waves[i].status = NDSP_WBUF_DONE;
		s->wave_submitted[i] = false;
	}
	s->decoded = NULL;
	s->decoded_samples = s->decoded_offset = 0;
	s->input_len = 0;
	s->pcm_frames = 0;
	s->eof = false;
	s->final_wave_submitted = false;
	s->source_pos = SPOTIFY_OGG_HEADER;
	s->total_audio_frames = 0;
	s->completed_audio_frames = 0;
	s->displayed_played_frames = 0;
	s->seek_sync = false;
}

static pump_step pump_end(bool success, const char *error)
{
	/* A sleep timer due at this track's end lets it finish instead. */
	if (success && repeat_mode == QUEUE_REPEAT_TRACK && !sleep_halt &&
	    !sleep_due && sleep_option != SETTINGS_SLEEP_TRACK) {
		player_rewind();
		return PUMP_AGAIN;
	}
	if (success) {
		player_release();
		player.phase = PLAYER_PHASE_FINISHED;
	} else {
		player_fail(error);
	}
	return PUMP_END;
}

/* Failed with one of the app's own messages. */
static pump_step pump_fail_id(str_id id)
{
	player_fail_id(id);
	return PUMP_END;
}

/* Sends the decoder to byte `at` and asks the download for what comes
 * there (track_stream_seek). The audio queued so far is dropped; the clock
 * shows `frame` until the decoder finds where it landed. */
static void seek_to_byte(size_t at, long long frame)
{
	player_stream *s = &player.s;
	ndspChnWaveBufClear(0);
	for (int i = 0; i < PLAYER_WAVE_BUFFERS; i++) {
		s->waves[i].status = NDSP_WBUF_DONE;
		s->wave_submitted[i] = false;
	}
	/* From here it scans for the next Ogg page, which tells it the
	 * sample it is at. */
	stb_vorbis_flush_pushdata(s->decoder);
	s->decoded = NULL;
	s->decoded_samples = s->decoded_offset = 0;
	s->input_len = 0;
	s->pcm_frames = 0;
	s->eof = false;
	s->final_wave_submitted = false;
	s->source_pos = at;
	s->completed_audio_frames = (size_t)frame;
	s->displayed_played_frames = (size_t)frame;
	s->seek_sync = true;
	s->seek_frame = frame;
	s->seek_decoded = 0;
	s->seek_byte = at;
	track_stream_seek(&dl.stream, at);
}

/* The byte where sample `frame` should be, as if the bit rate were even:
 * Vorbis is not, so the guess is corrected once the decoder knows where it
 * landed (seek_settle). */
static size_t seek_guess(long long frame, long long total_frames)
{
	size_t body = dl.stream.len - SPOTIFY_OGG_HEADER;
	if (total_frames <= 0 || frame <= 0)
		return SPOTIFY_OGG_HEADER;
	if (frame >= total_frames)
		return dl.stream.len;
	return SPOTIFY_OGG_HEADER +
	       (size_t)((unsigned long long)body * (unsigned long long)frame /
	                (unsigned long long)total_frames);
}

/* A frame of `samples` came out after a seek: once the decoder knows the
 * sample it ends at, the clock follows the real position. Landed more
 * than PLAYER_SEEK_SLACK_S off, it seeks once more, from where it landed,
 * at the file's average rate. */
#define PLAYER_SEEK_SLACK_S 2
static void seek_settle(int samples)
{
	player_stream *s = &player.s;
	s->seek_decoded += samples;
	int offset = stb_vorbis_get_sample_offset(s->decoder);
	if (offset < 0)
		return;
	s->seek_sync = false;
	long long landed = (long long)offset - s->seek_decoded;
	if (landed < 0)
		landed = 0;
	long long off = landed - s->seek_frame;
	long long slack = (long long)PLAYER_SEEK_SLACK_S * s->info.sample_rate;
	const sp_track *track = player_track();
	long long total = track && track->duration_ms > 0
	                  ? (long long)track->duration_ms * s->info.sample_rate /
	                    1000 : 0;
	if (!s->seek_refined && total > 0 && (off > slack || off < -slack)) {
		s->seek_refined = true;
		long long body = (long long)(dl.stream.len - SPOTIFY_OGG_HEADER);
		long long at = (long long)s->seek_byte - off * body / total;
		if (at < SPOTIFY_OGG_HEADER)
			at = SPOTIFY_OGG_HEADER;
		if (at > (long long)dl.stream.len)
			at = (long long)dl.stream.len;
		seek_to_byte((size_t)at, s->seek_frame);
		return;
	}
	/* The clock counts from where the audio after the seek starts. */
	long long base = (long long)s->completed_audio_frames + off;
	s->completed_audio_frames = base < 0 ? 0 : (size_t)base;
	s->displayed_played_frames = s->completed_audio_frames;
}

/* Moves the track playing to `permille` of its length, paused or not.
 * Only once the whole file is downloaded: seeking into a part still on
 * its way left the track silent on the console. */
void player_seek(int permille)
{
	player_stream *s = &player.s;
	const sp_track *track = player_track();
	if (player.phase != PLAYER_PHASE_PLAYING || !s->decoder_open ||
	    dl.task.abandoned || !dl.stream.data || !dl.stream.dl_done ||
	    dl.stream.len <= SPOTIFY_OGG_HEADER || !track ||
	    track->duration_ms <= 0)
		return;
	if (permille < 0)
		permille = 0;
	if (permille > 1000)
		permille = 1000;
	long long total = (long long)track->duration_ms * s->info.sample_rate /
	                  1000;
	long long frame = total * permille / 1000;
	s->seek_refined = false;
	seek_to_byte(seek_guess(frame, total), frame);
}

/* One step of download -> Vorbis -> PCM -> wave buffers. */
static pump_step pump_once(void)
{
	player_stream *s = &player.s;
	char error[256];

	for (int i = 0; i < PLAYER_WAVE_BUFFERS; i++) {
		if (s->wave_submitted[i] && s->waves[i].status == NDSP_WBUF_DONE) {
			s->completed_audio_frames += s->waves[i].nsamples;
			s->wave_submitted[i] = false;
		}
	}

	size_t available = track_stream_available(&dl.stream, s->source_pos);
	if (dl.stream.data && available > s->source_pos &&
	    s->input_len < PLAYER_INPUT_CAPACITY) {
		size_t copy = available - s->source_pos;
		if (copy > PLAYER_INPUT_CAPACITY - s->input_len)
			copy = PLAYER_INPUT_CAPACITY - s->input_len;
		memcpy(s->input + s->input_len, dl.stream.data + s->source_pos,
		       copy);
		s->input_len += copy;
		s->source_pos += copy;
	}

	if (!s->decoder && s->input_len > 0) {
		int consumed = 0;
		int vorbis_error = 0;
		s->decoder = stb_vorbis_open_pushdata(s->input, (int)s->input_len,
		                                      &consumed, &vorbis_error,
		                                      NULL);
		if (s->decoder) {
			if (consumed < 0 || (size_t)consumed > s->input_len)
				return pump_fail_id(STR_ERR_DECODER_OFFSET);
			memmove(s->input, s->input + consumed,
			        s->input_len - (size_t)consumed);
			s->input_len -= (size_t)consumed;
			s->info = stb_vorbis_get_info(s->decoder);
			if ((s->info.channels != 1 && s->info.channels != 2) ||
			    s->info.sample_rate == 0) {
				snprintf(error, sizeof(error),
				         tr(STR_ERR_VORBIS_CHANNELS_FMT), s->info.channels);
				return pump_end(false, error);
			}
			ndspChnSetRate(0, (float)s->info.sample_rate);
			s->decoder_open = true;
		} else if (vorbis_error != VORBIS_need_more_data) {
			snprintf(error, sizeof(error), tr(STR_ERR_VORBIS_OPEN_FMT),
			         vorbis_error);
			return pump_end(false, error);
		}
	}

	int wave_index = free_wave_index(s->waves);
	if (s->pcm_frames == PLAYER_FRAMES_PER_BUFFER) {
		if (wave_index < 0)
			return PUMP_YIELD;
		submit_pcm(wave_index);
		return PUMP_AGAIN;
	}

	if (s->decoded && s->decoded_offset < s->decoded_samples) {
		size_t amount = (size_t)(s->decoded_samples - s->decoded_offset);
		size_t room = PLAYER_FRAMES_PER_BUFFER - s->pcm_frames;
		if (amount > room)
			amount = room;
		for (size_t i = 0; i < amount; i++) {
			for (int channel = 0; channel < 2; channel++) {
				float sample = s->decoded[s->info.channels == 1 ? 0 : channel]
				                         [s->decoded_offset + (int)i];
				if (sample > 1.0f) sample = 1.0f;
				if (sample < -1.0f) sample = -1.0f;
				int value = (int)(sample * 32767.0f);
				s->pcm[(s->pcm_frames + i) * 2 + channel] = (int16_t)value;
			}
		}
		s->decoded_offset += (int)amount;
		s->pcm_frames += amount;
		if (s->decoded_offset == s->decoded_samples) {
			s->decoded = NULL;
			s->decoded_samples = s->decoded_offset = 0;
		}
		return PUMP_AGAIN;
	}

	bool decoder_needs_more = s->decoder_open && s->input_len == 0;
	if (s->decoder && s->input_len > 0) {
		int channels = 0;
		int samples = 0;
		int used = stb_vorbis_decode_frame_pushdata(
		               s->decoder, s->input, (int)s->input_len, &channels,
		               &s->decoded, &samples);
		if (used < 0 || (size_t)used > s->input_len)
			return pump_fail_id(STR_ERR_DECODER_BLOCK);
		if (used > 0) {
			memmove(s->input, s->input + used, s->input_len - (size_t)used);
			s->input_len -= (size_t)used;
		}
		if (samples > 0) {
			if (channels != s->info.channels)
				return pump_fail_id(STR_ERR_CHANNELS_CHANGED);
			s->decoded_samples = samples;
			s->decoded_offset = 0;
			if (s->seek_sync)
				seek_settle(samples);
			return PUMP_AGAIN;
		}
		if (used > 0)
			return PUMP_AGAIN;
		decoder_needs_more = true;
	}

	available = track_stream_available(&dl.stream, s->source_pos);
	/* The end of the file, or a download that stopped before the bytes the
	 * decoder needs next. */
	bool at_end = dl.stream.len && s->source_pos >= dl.stream.len;
	bool stuck = dl.task.done && !at_end && available <= s->source_pos;
	bool no_more_data = (at_end || stuck) &&
	                    (!s->decoder_open || decoder_needs_more);
	if (no_more_data && !s->eof) {
		if (stuck || dl.stream.dl_failed) {
			snprintf(error, sizeof(error), tr(STR_ERR_DOWNLOAD_FAILED_FMT),
			         dl.stream.dl_err);
			return pump_end(false, error);
		}
		if (!s->decoder_open)
			return pump_fail_id(STR_ERR_NO_VORBIS);
		s->input_len = 0;
		s->eof = true;
	}

	if (s->input_len == PLAYER_INPUT_CAPACITY)
		return pump_fail_id(STR_ERR_VORBIS_TOO_LARGE);
	if (s->eof && s->pcm_frames == 0 && !s->final_wave_submitted)
		s->final_wave_submitted = true;
	if (s->eof && s->pcm_frames > 0 && !s->final_wave_submitted) {
		wave_index = free_wave_index(s->waves);
		if (wave_index >= 0) {
			submit_pcm(wave_index);
			s->final_wave_submitted = true;
			return PUMP_AGAIN;
		}
	}
	if (s->eof && s->pcm_frames == 0 && s->final_wave_submitted) {
		bool playing = false;
		for (int i = 0; i < PLAYER_WAVE_BUFFERS; i++)
			if (s->waves[i].status == NDSP_WBUF_QUEUED ||
			    s->waves[i].status == NDSP_WBUF_PLAYING)
				playing = true;
		if (!playing)
			return pump_end(s->total_audio_frames > 0, tr(STR_ERR_NO_AUDIO));
	}
	return PUMP_YIELD;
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

/* Once the download, which runs from the start of the file, is past where
 * the track was left, it moves there and sounds: only bytes already in are
 * read. A download that failed before leaves it playing from the start. */
static void player_resume_tick(void)
{
	player_stream *s = &player.s;
	const sp_track *track = player_track();
	if (!resume_ms || !s->decoder_open || dl.task.abandoned || !dl.stream.data ||
	    dl.stream.len <= SPOTIFY_OGG_HEADER || !track ||
	    track->duration_ms <= 0)
		return;
	long long total = (long long)track->duration_ms * s->info.sample_rate /
	                  1000;
	long long frame = (long long)resume_ms * s->info.sample_rate / 1000;
	size_t at = seek_guess(frame, total);
	if (dl.stream.dl_done ||
	    track_stream_available(&dl.stream, SPOTIFY_OGG_HEADER) >=
	    resume_needed(at, dl.stream.len)) {
		s->seek_refined = false;
		seek_to_byte(at, frame);
	} else if (!dl.task.done) {
		return;
	}
	resume_ms = 0;
	player_apply_pause();
}

/* Once per frame from the main loop, on every tab: decodes until the
 * wave buffers are full or the download is behind, so the frame's wait for
 * VBlank only comes once the DSP has its cushion. */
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
		if (!player.s.preparing) {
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
	if (player.phase != PLAYER_PHASE_PLAYING)
		return;
	/* The download fills the holes after where the decoder reads first. */
	if (!dl.task.abandoned)
		track_stream_hint(&dl.stream, player.s.source_pos);
	for (int step = 0; step < PLAYER_PUMP_MAX_STEPS; step++)
		if (pump_once() != PUMP_AGAIN)
			break;
	player_resume_tick();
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
	return player.phase == PLAYER_PHASE_PLAYING && player.s.decoder_open &&
	       !dl.task.abandoned && dl.stream.dl_done &&
	       dl.stream.len > SPOTIFY_OGG_HEADER && track &&
	       track->duration_ms > 0;
}

/* "Previous": a few seconds in, the track starts over, from memory. */
void player_previous(void)
{
	if (player_prev_restarts(player_seekable(), player_position_ms())) {
		resume_ms = 0;
		player_rewind();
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

/* The keyboard takes the main thread over: the DSP would run dry, so the
 * track pauses while it is open. */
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
	player_stream *s = &player.s;
	/* Where it will start from, while it is on its way there. */
	if (resume_ms && (player.phase == PLAYER_PHASE_RESTORED ||
	                  player.phase == PLAYER_PHASE_LOADING ||
	                  player.phase == PLAYER_PHASE_PLAYING))
		return resume_ms;
	if (player.phase != PLAYER_PHASE_PLAYING || !s->decoder_open ||
	    !s->info.sample_rate)
		return 0;
	size_t played_frames = s->completed_audio_frames;
	if (!player.paused && !player.held) {
		u16 current_sequence = ndspChnGetWaveBufSeq(0);
		for (int i = 0; i < PLAYER_WAVE_BUFFERS; i++)
			if (s->wave_submitted[i] &&
			    s->waves[i].sequence_id == current_sequence) {
				u32 position = ndspChnGetSamplePos(0);
				if (position < s->waves[i].nsamples)
					played_frames += position;
				break;
			}
		s->displayed_played_frames = played_frames;
	} else {
		played_frames = s->displayed_played_frames;
	}
	return (uint32_t)((uint64_t)played_frames * 1000 / s->info.sample_rate);
}

player_info player_snapshot(void)
{
	const sp_track *track = player_track();
	/* An abandoned download is the skipped track's, not this one's. */
	const download_job *job = dl.task.abandoned ? NULL : &dl;
	/* What is there from where the decoder reads: after a seek ahead, the
	 * bar shows how far the audio can go on, not the holes behind. */
	size_t ahead = job ? track_stream_available(&job->stream,
	                                            player.s.source_pos) : 0;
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
	sound_mono = mono;
	apply_sound_mode();
}

void player_close_audio(void)
{
	if (ndsp_up)
		ndspExit();
}

bool player_held(void)
{
	return player.held;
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
