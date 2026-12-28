/* The lyrics on the top screen (STYLES.md 7.5): the column, which lines
 * show and where. A lyric line may wrap into several rows and is never
 * shown in part. Pure C with no 3DS headers, tested in
 * tests/native_logic_test.c. */
#ifndef LYRICS_LAYOUT_H
#define LYRICS_LAYOUT_H

#include "layout.h"
#include "status_layout.h"

#include <stdbool.h>

/* The most rows a column holds, and one lyric line wraps into. */
#define LYRICS_ROWS_VISIBLE_MAX 16
#define LYRICS_LINE_ROWS_MAX 8
/* The scroll indicator of a page of plain lyrics (5.11), right of the
 * column. */
#define LYRICS_SCROLL_W 4

/* How many rows line `line` wraps into: at least 1. */
typedef int (*lyrics_rows_fn)(int line, void *ctx);

typedef struct {
	int line;   /* in the document */
	int row;    /* its first row on screen */
} lyrics_placed;

/* The text's column, under the status bar when it shows. */
static inline ui_rect lyrics_area(bool bar)
{
	int top = bar ? STATUS_H + SP_2 : SP_3;
	ui_rect r = { SP_4, top, SCREEN_TOP_W - 2 * SP_4, SCREEN_H - SP_3 - top };
	return r;
}

static inline int lyrics_visible_rows(bool bar, int row_h)
{
	int n = row_h > 0 ? lyrics_area(bar).h / row_h : 0;
	return n > LYRICS_ROWS_VISIBLE_MAX ? LYRICS_ROWS_VISIBLE_MAX : n;
}

/* Synced lyrics are a stack of verses in pixels, the current one centred in
 * the column and set larger, `gap` between them. Every verse is wrapped for
 * the large size, so it keeps its rows whichever size it is drawn at. */
typedef struct {
	int row_h, big_h;   /* a row's height, and the current verse's */
	int gap, area_h;
} lyrics_metrics;

/* A change of verse slides the stack for this long. */
#define LYRICS_ANIM_MS 300
/* Further than this many verses (a seek), it jumps instead. */
#define LYRICS_ANIM_MAX_JUMP 3

/* The verse in the middle: the first one before any is sung. */
static inline int lyrics_anchor(int count, int current)
{
	return current < 0 ? 0 : current >= count ? count - 1 : current;
}

static inline int lyrics_block_h(int line, int current, lyrics_rows_fn rows_of,
                                 void *ctx, const lyrics_metrics *m)
{
	return rows_of(line, ctx) * (line == current ? m->big_h : m->row_h);
}

/* Where verse `line` starts, from the column's top, with `current` (-1 for
 * none) being sung. It may fall outside the column. */
static inline int lyrics_stack_y(int count, int current, int line,
                                 lyrics_rows_fn rows_of, void *ctx,
                                 const lyrics_metrics *m)
{
	int anchor = lyrics_anchor(count, current);
	int y = (m->area_h -
	         lyrics_block_h(anchor, current, rows_of, ctx, m)) / 2;
	for (int i = anchor; i < line; i++)
		y += lyrics_block_h(i, current, rows_of, ctx, m) + m->gap;
	for (int i = anchor - 1; i >= line; i--)
		y -= lyrics_block_h(i, current, rows_of, ctx, m) + m->gap;
	return y;
}

/* Whether verse `line` is whole inside the column; the middle one always
 * counts. */
static inline bool lyrics_stack_shows(int count, int current, int line,
                                      lyrics_rows_fn rows_of, void *ctx,
                                      const lyrics_metrics *m)
{
	if (line == lyrics_anchor(count, current))
		return true;
	int y = lyrics_stack_y(count, current, line, rows_of, ctx, m);
	return y >= 0 &&
	       y + lyrics_block_h(line, current, rows_of, ctx, m) <= m->area_h;
}

/* The verses that show, `*first` to `*last`; false with no lyrics. */
static inline bool lyrics_stack_range(int count, int current,
                                      lyrics_rows_fn rows_of, void *ctx,
                                      const lyrics_metrics *m, int *first,
                                      int *last)
{
	if (count <= 0)
		return false;
	*first = *last = lyrics_anchor(count, current);
	while (*first > 0 && lyrics_stack_shows(count, current, *first - 1,
	                                        rows_of, ctx, m))
		(*first)--;
	while (*last < count - 1 &&
	       lyrics_stack_shows(count, current, *last + 1, rows_of, ctx, m))
		(*last)++;
	return true;
}

/* How far a slide of LYRICS_ANIM_MS has gone, 0 to 1, slowing at the end. */
static inline float lyrics_ease(unsigned ms)
{
	if (ms >= LYRICS_ANIM_MS)
		return 1.0f;
	float left = 1.0f - (float)ms / LYRICS_ANIM_MS;
	return 1.0f - left * left * left;
}

static inline float lyrics_mix(float from, float to, float t)
{
	return from + (to - from) * t;
}

/* Between the cover (0) and the lyrics over it (1): the change takes
 * LYRICS_FADE_MS, from wherever it was when asked for. */
#define LYRICS_FADE_MS 400

static inline float lyrics_fade(float from, bool on, unsigned ms)
{
	float left = ms >= LYRICS_FADE_MS
	             ? 0.0f : 1.0f - (float)ms / LYRICS_FADE_MS;
	return lyrics_mix(from, on ? 1.0f : 0.0f, 1.0f - left * left * left);
}

/* The words come in once the cover is mostly veiled, and leave first. */
static inline float lyrics_text_alpha(float fade)
{
	float a = (fade - 0.4f) / 0.6f;
	return a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a;
}

/* Plain lyrics: the page from line `first` down. */
static inline int lyrics_place_page(int count, int first, int visible,
                                    lyrics_rows_fn rows_of, void *ctx,
                                    lyrics_placed *out)
{
	int n = 0, row = 0;
	for (int i = first < 0 ? 0 : first; i < count && n < visible; i++) {
		int rows = rows_of(i, ctx);
		if (n && row + rows > visible)
			break;
		out[n++] = (lyrics_placed){ i, row };
		row += rows;
	}
	return n;
}

/* The furthest the page's first line goes: the one from which the rest
 * fits. */
static inline int lyrics_max_scroll(int count, int visible,
                                    lyrics_rows_fn rows_of, void *ctx)
{
	int rows = 0, first = count;
	while (first > 0) {
		rows += rows_of(first - 1, ctx);
		if (rows > visible)
			break;
		first--;
	}
	return count > 0 && first == count ? count - 1 : first;
}

#endif
