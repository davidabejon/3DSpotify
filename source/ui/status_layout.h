/* The top screen with and without the status bar (docs/STYLES.md 5.22).
 * Pure C with no 3DS headers, tested in tests/native_logic_test.c. Whole
 * pixels throughout.
 *
 * Hidden, every view keeps its old measures: with `bar` false each
 * function returns exactly what the top screen used before the bar. Shown,
 * the bar takes y 0..20 and what is under it starts at y >= 24
 * (STATUS_H + SP_1):
 *
 *                       hidden   shown
 *   top_card_y            12       24   now playing card, whole biography
 *   top_panel_y           16       24   account card, Settings, manager
 *   top_panel_pad_bottom  16        8   under a panel's description
 *   top_art_big          216      200   the big cover
 *   about_row_pitch       20       18   the credits' rows
 *
 * The bar itself, x 0..400 and y 0..20, with no fill of its own: what it
 * shows is centred on y 10, the icons at y 2..18. The console's group
 * (battery, clock, ...) is aligned right on x 388 (e3) and placed right to
 * left; the app's (sleep timer, downloads) left on x 12. e2 between
 * elements, e1 between an icon and its text. */
#ifndef STATUS_LAYOUT_H
#define STATUS_LAYOUT_H

#include "theme.h"

#include <stdbool.h>

#define STATUS_H 20
#define STATUS_CY (STATUS_H / 2)
#define STATUS_ICON_Y ((STATUS_H - ICON_S) / 2)
#define STATUS_RIGHT (SCREEN_TOP_W - SP_3)
#define STATUS_LEFT SP_3
#define STATUS_GAP SP_2
#define STATUS_ICON_GAP SP_1

/* Places `n` elements `w[i]` wide from `right` leftwards, the first the
 * rightmost, e2 apart; one 0 wide is left out (x[i] = -1). Returns the left
 * edge of the last one placed (`right` with none). */
static inline int status_place_right(const int *w, int n, int right, int *x)
{
	int at = right, left = right;
	for (int i = 0; i < n; i++) {
		if (w[i] <= 0) {
			x[i] = -1;
			continue;
		}
		x[i] = at - w[i];
		left = x[i];
		at = x[i] - STATUS_GAP;
	}
	return left;
}

/* The same from `left` rightwards; returns the right edge of the last. */
static inline int status_place_left(const int *w, int n, int left, int *x)
{
	int at = left, right = left;
	for (int i = 0; i < n; i++) {
		if (w[i] <= 0) {
			x[i] = -1;
			continue;
		}
		x[i] = at;
		right = at + w[i];
		at = right + STATUS_GAP;
	}
	return right;
}

static inline int top_card_y(bool bar)
{
	return bar ? STATUS_H + SP_1 : SP_3;
}

static inline int top_panel_y(bool bar)
{
	return bar ? STATUS_H + SP_1 : SP_4;
}

static inline int top_panel_pad_bottom(bool bar)
{
	return bar ? SP_2 : SP_4;
}

static inline int top_art_big(bool bar)
{
	return bar ? ART_BIG_BAR : ART_BIG;
}

static inline int about_row_pitch(bool bar)
{
	return bar ? 18 : 20;
}

#endif
