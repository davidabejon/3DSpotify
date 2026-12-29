/* The queue as it was left, in a file beside the config (queue.bin): the
 * tracks, the order they play in, the position and the point of the track.
 * Pure C with no 3DS headers, tested in tests/native_logic_test.c.
 *
 * The file is this build's own layout: another size of sp_track, or anything
 * that does not add up, reads as no queue at all. It holds no secret. */
#ifndef RESUME_LOGIC_H
#define RESUME_LOGIC_H

#include "spclient.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define RESUME_MAGIC 0x31515233u   /* "3RQ1" */

typedef struct {
	uint32_t magic;
	uint32_t track_size;          /* sizeof(sp_track) */
	int32_t  count, pos;          /* tracks, and the position playing */
	uint32_t position_ms;         /* into that track */
	/* main.c's queue_kind, its playlist or album and the next item. */
	int32_t  source, next_from;
	int32_t  origin_kind;         /* details.h's origin_kind */
	char     username[128];       /* whose queue it is */
	char     playlist[SP_URI_MAX];
	char     origin_name[128];
} resume_header;

#define RESUME_END(s) ((s)[sizeof(s) - 1] = '\0')

/* `order` holds every index from 0 to count - 1 once. */
static inline bool resume_order_ok(const int *order, int count)
{
	for (int i = 0; i < count; i++)
		if (order[i] < 0 || order[i] >= count)
			return false;
	for (int i = 0; i < count; i++)
		for (int k = i + 1; k < count; k++)
			if (order[i] == order[k])
				return false;
	return true;
}

/* Writes `h` (its magic and track size filled in here), the order and the
 * tracks. */
static inline bool resume_write(FILE *f, resume_header *h, const int *order,
                                const sp_track *tracks)
{
	if (h->count <= 0)
		return false;
	h->magic = RESUME_MAGIC;
	h->track_size = (uint32_t)sizeof(sp_track);
	size_t n = (size_t)h->count;
	return fwrite(h, sizeof(*h), 1, f) == 1 &&
	       fwrite(order, sizeof(order[0]), n, f) == n &&
	       fwrite(tracks, sizeof(tracks[0]), n, f) == n;
}

/* Reads a queue of at most `max` tracks. On false, `order` and `tracks` may
 * hold anything. */
static inline bool resume_read(FILE *f, resume_header *h, int *order,
                               sp_track *tracks, int max)
{
	if (fread(h, sizeof(*h), 1, f) != 1 || h->magic != RESUME_MAGIC ||
	    h->track_size != (uint32_t)sizeof(sp_track) || h->count <= 0 ||
	    h->count > max || h->pos < 0 || h->pos >= h->count ||
	    h->next_from < 0)
		return false;
	size_t n = (size_t)h->count;
	if (fread(order, sizeof(order[0]), n, f) != n ||
	    fread(tracks, sizeof(tracks[0]), n, f) != n ||
	    !resume_order_ok(order, h->count))
		return false;
	RESUME_END(h->username);
	RESUME_END(h->playlist);
	RESUME_END(h->origin_name);
	for (size_t i = 0; i < n; i++) {
		sp_track *t = &tracks[i];
		RESUME_END(t->uri);
		RESUME_END(t->name);
		RESUME_END(t->artist);
		RESUME_END(t->album);
		RESUME_END(t->art_small);
		RESUME_END(t->art_large);
		RESUME_END(t->album_uri);
		RESUME_END(t->artist_uri);
		if (t->file_count < 0 || t->file_count > SP_MAX_FILES)
			t->file_count = 0;
	}
	return true;
}

/* How much of a file of `len` bytes, counted from its start, a resume at
 * byte `at` waits for. `at` assumes an even bit rate, which Vorbis is not:
 * the margin covers where the point may really be. */
static inline size_t resume_needed(size_t at, size_t len)
{
	size_t margin = len / 20 + 64 * 1024;
	return at < len && len - at > margin ? at + margin : len;
}

#endif
