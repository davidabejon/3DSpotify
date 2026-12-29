/* The track's sound: a thread above the interface's turns the downloaded
 * bytes into Vorbis, PCM and the DSP's wave buffers, so nothing the screens
 * do cuts it. It owns the decoder and channel 0 while a track is loaded.
 *
 * The main thread tells it what to do through a queue of commands
 * (audio_queue_logic.h) and reads how it goes with audio_read. The player
 * (player.h) drives it. Every call here is for the main thread; pause,
 * volume and mono go to the DSP directly, which takes calls from any. */
#ifndef AUDIO_H
#define AUDIO_H

#include "lang.h"
#include "track.h"
#include "worker.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
	AUDIO_PLAYING,        /* or still waiting for bytes */
	AUDIO_FINISHED,       /* the whole track has sounded */
	AUDIO_FAILED          /* `error_id` or `error` say why */
} audio_end;

typedef struct {
	audio_end end;
	/* When failed: the message, and the number it takes if its format
	 * has one. STR_ERR_DOWNLOAD_FAILED_FMT takes the stream's dl_err. */
	str_id error;
	int error_code;
	bool decoder_open;
	/* Silent until the download passes the point to resume from. */
	bool resume_pending;
	bool sounded;         /* audio has gone to the DSP */
	uint32_t position_ms;
	size_t source_pos;    /* how far the decoder has read the file */
} audio_status;

typedef struct {
	/* Both stay where they are until audio_unload. */
	track_stream *stream;
	const worker *download;
	uint32_t duration_ms;
	uint32_t resume_ms;   /* 0: from the start */
	bool paused;
	bool loop;            /* start over at the end */
	float volume;
} audio_params;

/* The DSP and the thread, set up once and kept for the whole run. */
bool audio_open(void);
void audio_close(void);
void audio_set_mono(bool mono);

/* The buffers a track needs, then the track; false with no memory. */
bool audio_alloc(void);
void audio_start(const audio_params *params);
/* Waits for the thread to let go, then frees: the stream may go after. */
void audio_unload(void);
bool audio_loaded(void);

void audio_pause(bool paused);
void audio_loop(bool loop);
void audio_seek(int permille);
void audio_rewind(void);
void audio_volume(float volume);

/* As of the thread's last step, a few milliseconds ago at most. */
audio_status audio_read(void);

#endif
