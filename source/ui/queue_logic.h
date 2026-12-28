/* The playback queue's order, decided without console headers so the
 * native tests can check it.
 *
 * The queue's tracks stay in the order of the list they came from; what
 * plays when is `order`, a permutation of their indexes, and the player
 * walks it by position. Shuffling only rewrites `order`, so turning it off
 * finds the list's own order again. */
#ifndef QUEUE_LOGIC_H
#define QUEUE_LOGIC_H

#include "spclient.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* A radio asks for more once this many tracks or fewer are left after the
 * one playing. */
#define QUEUE_RADIO_LEFT 2

/* xorshift32: plenty for a shuffle, and the same on the console and in
 * the tests. A zero state would stay zero, so it never is. */
static inline uint32_t queue_rng_next(uint32_t *state)
{
	uint32_t x = *state ? *state : 0x9E3779B9u;
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	*state = x;
	return x;
}

static inline void queue_order_identity(int *order, int count)
{
	for (int i = 0; i < count; i++)
		order[i] = i;
}

/* Fisher-Yates over order[from..count-1]; the rest keeps its place. */
static inline void queue_shuffle_tail(int *order, int count, int from,
                                      uint32_t *rng)
{
	if (from < 0)
		from = 0;
	for (int i = count - 1; i > from; i--) {
		int j = from + (int)(queue_rng_next(rng) % (uint32_t)(i - from + 1));
		int t = order[i];
		order[i] = order[j];
		order[j] = t;
	}
}

/* A new queue of `count` tracks that starts at track `track`. In order, the
 * list plays from there, with the earlier tracks behind it for "previous";
 * shuffled, `track` plays first and every other one follows in a random
 * order. Returns the position to play, or -1 for a track outside it. */
static inline int queue_order_start(int *order, int count, int track,
                                    bool shuffle, uint32_t *rng)
{
	if (track < 0 || track >= count)
		return -1;
	queue_order_identity(order, count);
	if (!shuffle)
		return track;
	order[0] = track;
	order[track] = 0;
	queue_shuffle_tail(order, count, 1, rng);
	return 0;
}

/* Shuffle switched while position `pos` plays: the queue starts again from
 * that track, as queue_order_start would. Returns the track's new
 * position. */
static inline int queue_order_reshuffle(int *order, int count, int pos,
                                        bool shuffle, uint32_t *rng)
{
	if (pos < 0 || pos >= count)
		return pos;
	return queue_order_start(order, count, order[pos], shuffle, rng);
}

/* `added` tracks were put at the end of a queue that had `count`: they
 * play after the rest, or, shuffled, anywhere after position `pos`. The
 * tracks already there keep their order among themselves, so the queue on
 * screen does not jump around as it grows. Returns the new count. */
static inline int queue_order_append(int *order, int count, int added,
                                     int pos, bool shuffle, uint32_t *rng)
{
	int from = pos < 0 ? 0 : pos + 1;
	for (int i = 0; i < added; i++, count++) {
		int slot = count;
		if (shuffle && from < count)
			slot = from + (int)(queue_rng_next(rng) %
			                    (uint32_t)(count - from + 1));
		memmove(order + slot + 1, order + slot,
		        (size_t)(count - slot) * sizeof(order[0]));
		order[slot] = count;
	}
	return count;
}

/* The position of track `track` in the order, or -1. */
static inline int queue_position_of(const int *order, int count, int track)
{
	for (int i = 0; i < count; i++)
		if (order[i] == track)
			return i;
	return -1;
}

/* Takes position `at` out of the order of `count` tracks. Returns the
 * track it named, which the caller takes out of its array, or -1; the
 * tracks after that one are renumbered to close the gap. */
static inline int queue_order_remove(int *order, int count, int at)
{
	if (at < 0 || at >= count)
		return -1;
	int track = order[at];
	memmove(order + at, order + at + 1,
	        (size_t)(count - at - 1) * sizeof(order[0]));
	for (int i = 0; i < count - 1; i++)
		if (order[i] > track)
			order[i]--;
	return track;
}

/* Whether the order only grew at its end since it was `seen`: the rows on
 * screen are all where they were. */
static inline bool queue_only_grew(const int *seen, int seen_count,
                                   const int *order, int count)
{
	return count >= seen_count &&
	       memcmp(seen, order, (size_t)seen_count * sizeof(order[0])) == 0;
}

/* Where the focus goes once the order changed: with its track `anchor`, or,
 * if that left the queue (-1), the same position, within the list. */
static inline int queue_focus_follow(const int *order, int count, int anchor,
                                     int selected)
{
	int at = anchor >= 0 ? queue_position_of(order, count, anchor) : -1;
	if (at >= 0)
		return at;
	if (selected >= count)
		selected = count - 1;
	return selected < 0 ? 0 : selected;
}

/* Where the focus goes once the row it was on, `selected`, is removed: the
 * row before it, or the first. */
static inline int queue_focus_removed(int selected)
{
	return selected > 0 ? selected - 1 : 0;
}

/* The position `direction` (-1 or +1) steps from `pos`, or -1: the queue
 * does not wrap. */
static inline int queue_step(int pos, int count, int direction)
{
	if (count <= 0 || pos < 0 || pos >= count ||
	    (direction != -1 && direction != 1))
		return -1;
	int next = pos + direction;
	return next >= 0 && next < count ? next : -1;
}

/* The player's repeat button: nothing, the whole queue, or one track. Kept
 * in the config as its number. */
typedef enum {
	QUEUE_REPEAT_OFF,
	QUEUE_REPEAT_QUEUE,
	QUEUE_REPEAT_TRACK,
	QUEUE_REPEAT_COUNT
} queue_repeat;

/* The mode after `mode` as the button cycles through them. */
static inline queue_repeat queue_repeat_next(queue_repeat mode)
{
	return (queue_repeat)(((int)mode + 1) % QUEUE_REPEAT_COUNT);
}

/* Whether the ends of the queue join: repeating it, once nothing more is
 * coming to its end (a radio's batch, a playlist's next page). */
static inline bool queue_wraps(queue_repeat mode, bool more_coming)
{
	return mode == QUEUE_REPEAT_QUEUE && !more_coming;
}

/* queue_step, or with `wrap` the other end once past one. */
static inline int queue_step_wrap(int pos, int count, int direction,
                                  bool wrap)
{
	int next = queue_step(pos, count, direction);
	if (next >= 0 || !wrap || count <= 0 || pos < 0 || pos >= count ||
	    (direction != -1 && direction != 1))
		return next;
	return direction > 0 ? 0 : count - 1;
}

/* The position that follows a track that ended at `pos`, or -1. Only the
 * end of a track repeats it: previous and next still move. */
static inline int queue_after_end(int pos, int count, queue_repeat mode,
                                  bool wrap)
{
	if (mode == QUEUE_REPEAT_TRACK)
		return pos >= 0 && pos < count ? pos : -1;
	return queue_step_wrap(pos, count, 1, wrap);
}

/* A radio queue playing position `pos` wants its next batch. */
static inline bool queue_wants_more(int pos, int count)
{
	return pos >= 0 && count - pos - 1 <= QUEUE_RADIO_LEFT;
}

/* Keeps, in their order, the tracks of `fresh` that are neither in `queue`
 * nor earlier in `fresh` (a radio often brings its seed back, and the
 * next batch overlaps the last). Returns how many are left. */
static inline int queue_drop_known(const sp_track *queue, int count,
                                   sp_track *fresh, int n)
{
	int kept = 0;
	for (int i = 0; i < n; i++) {
		bool known = !fresh[i].uri[0];
		for (int j = 0; j < count && !known; j++)
			known = strcmp(queue[j].uri, fresh[i].uri) == 0;
		for (int j = 0; j < kept && !known; j++)
			known = strcmp(fresh[j].uri, fresh[i].uri) == 0;
		if (known)
			continue;
		if (kept != i)
			fresh[kept] = fresh[i];
		kept++;
	}
	return kept;
}

/* Keeps, in their order, the tracks of `fresh` whose URI is not one of the
 * `gone` (those removed from a radio must not come back). Returns how many
 * are left. */
static inline int queue_drop_uris(sp_track *fresh, int n,
                                  const char gone[][SP_URI_MAX], int count)
{
	int kept = 0;
	for (int i = 0; i < n; i++) {
		bool found = false;
		for (int j = 0; j < count && !found; j++)
			found = strcmp(fresh[i].uri, gone[j]) == 0;
		if (found)
			continue;
		if (kept != i)
			fresh[kept] = fresh[i];
		kept++;
	}
	return kept;
}

#endif
