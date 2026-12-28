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

/* Synced lyrics: the current line (the first one before any is) centred in
 * the column, those around it above and below while they fit whole.
 * Returns how many were placed in `out`, which holds `visible`. */
static inline int lyrics_place_synced(int count, int current, int visible,
                                      lyrics_rows_fn rows_of, void *ctx,
                                      lyrics_placed *out)
{
	if (count <= 0 || visible <= 0)
		return 0;
	int anchor = current < 0 ? 0 : current >= count ? count - 1 : current;
	int height = rows_of(anchor, ctx);
	int top = height < visible ? (visible - height) / 2 : 0;
	int n = 0;
	out[n++] = (lyrics_placed){ anchor, top };
	int row = top;
	for (int i = anchor - 1; i >= 0 && n < visible; i--) {
		row -= rows_of(i, ctx);
		if (row < 0)
			break;
		out[n++] = (lyrics_placed){ i, row };
	}
	row = top + height;
	for (int i = anchor + 1; i < count && n < visible; i++) {
		int rows = rows_of(i, ctx);
		if (row + rows > visible)
			break;
		out[n++] = (lyrics_placed){ i, row };
		row += rows;
	}
	return n;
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
