/* The commands the main thread sends the audio thread (audio.h), in order,
 * without console headers so the native tests can check it. The caller
 * locks around each call. */
#ifndef AUDIO_QUEUE_LOGIC_H
#define AUDIO_QUEUE_LOGIC_H

#include <stdbool.h>

typedef enum {
	AUDIO_CMD_START,      /* the track set up by audio_start */
	AUDIO_CMD_STOP,       /* let go of it */
	AUDIO_CMD_REWIND,     /* from its start again */
	AUDIO_CMD_SEEK,       /* value: permille of the track */
	AUDIO_CMD_LOOP,       /* value: 1 the track starts over at its end */
	AUDIO_CMD_QUIT        /* the app is closing */
} audio_cmd_kind;

typedef struct {
	audio_cmd_kind kind;
	int value;
} audio_cmd;

#define AUDIO_QUEUE_MAX 16

typedef struct {
	audio_cmd items[AUDIO_QUEUE_MAX];
	unsigned head, count;
} audio_queue;

/* Only the latest of these counts: a dragged bar sends one a frame. */
static inline bool audio_cmd_replaces(audio_cmd_kind kind)
{
	return kind == AUDIO_CMD_SEEK || kind == AUDIO_CMD_LOOP;
}

/* False when full. One like the last one waiting may take its place. */
static inline bool audio_queue_push(audio_queue *q, audio_cmd cmd)
{
	if (q->count && audio_cmd_replaces(cmd.kind)) {
		audio_cmd *last = &q->items[(q->head + q->count - 1) %
		                            AUDIO_QUEUE_MAX];
		if (last->kind == cmd.kind) {
			last->value = cmd.value;
			return true;
		}
	}
	if (q->count == AUDIO_QUEUE_MAX)
		return false;
	q->items[(q->head + q->count) % AUDIO_QUEUE_MAX] = cmd;
	q->count++;
	return true;
}

static inline bool audio_queue_pop(audio_queue *q, audio_cmd *out)
{
	if (!q->count)
		return false;
	*out = q->items[q->head];
	q->head = (q->head + 1) % AUDIO_QUEUE_MAX;
	q->count--;
	return true;
}

#endif
