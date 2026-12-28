/* The top screen with and without the status bar (docs/STYLES.md 5.22).
 * Pure C with no 3DS headers, tested in tests/native_logic_test.c. Whole
 * pixels throughout.
 *
 * Hidden, every view keeps its old measures: with `bar` false each
 * function returns exactly what the top screen used before the bar. Shown,
 * the bar takes y 0..20, what is under it starts at y >= 28
 * (STATUS_H + SP_2) and what is centred, is centred on y 20..240
 * (top_center_y):
 *
 *                       hidden   shown
 *   top_card_y            12       28   now playing card, whole biography
 *   top_panel_y           16       28   the account card (Settings' root)
 *   top_page_y            16       36   a Settings page's panel, manager
 *   top_page_pad          16       12   inside it, over its title
 *   top_panel_pad_bottom  16        8   under a panel's description
 *   top_art_big          216      200   the big cover
 *   about_row_pitch       20       18   the credits' rows
 *
 * The bar itself, x 0..400 and y 0..20: a `capa` band with a `tinta` line
 * at its foot. What it shows is centred on y 10; the icons' boxes take
 * y 2..18 and what they draw y 5..14. Three groups: the clock, the Wi-Fi
 * and the headphones from x 12 (e3) rightwards; the battery aligned right
 * on x 388; the sleep timer and the downloads centred on x 200. e2 between
 * elements, e1 between an icon and its text. */
#ifndef STATUS_LAYOUT_H
#define STATUS_LAYOUT_H

#include "theme.h"

#include <stdbool.h>

#define STATUS_H 20
/* The band (STYLES.md 5.22): a `capa` panel over y 0..19 and its 1 px
 * `tinta` line at y 19, the bottom edge of a panel with no relief (5.1). */
#define STATUS_LINE_Y (STATUS_H - OUTLINE_W)
#define STATUS_CY (STATUS_H / 2)
#define STATUS_ICON_Y ((STATUS_H - ICON_S) / 2)
#define STATUS_RIGHT (SCREEN_TOP_W - SP_3)
#define STATUS_LEFT SP_3
#define STATUS_GAP SP_2
#define STATUS_ICON_GAP SP_1

/* The battery's fill, inside ICON_BATTERY's outline (gen_icons.py): x 4..9
 * and y 6..9 of the icon, STATUS_BATTERY_FILL_W wide when full. */
#define STATUS_BATTERY_FILL_X 4
#define STATUS_BATTERY_FILL_Y 6
#define STATUS_BATTERY_FILL_H 4
/* The bolt draws only columns 4..11 of its box (gen_icons.py), so it is
 * placed by them; the battery 1 px after, its outline a column into its
 * own box: 2 px between the two. */
#define STATUS_BOLT_X 4
#define STATUS_BOLT_W 8
#define STATUS_BOLT_ADVANCE (STATUS_BOLT_W + 1)
/* Low, the battery and its percentage go in a chip (STYLES.md 5.22): e1
 * either side of them, y 1..18, a row of the band clear of its line. */
#define STATUS_CHIP_PAD SP_1
#define STATUS_CHIP_Y 1
#define STATUS_CHIP_H (STATUS_LINE_Y - 2 * STATUS_CHIP_Y)

/* An icon and, when `text_w` > 0, its text e1 after it: the sleep timer,
 * the downloads. */
static inline int status_icon_text_w(int text_w)
{
	return ICON_S + (text_w > 0 ? STATUS_ICON_GAP + text_w : 0);
}

/* Whether a group ending at `left_end` keeps e2 clear of the next one,
 * starting at `right_start`: if the centre group does not, it is left
 * out. */
static inline bool status_groups_clear(int left_end, int right_start)
{
	return left_end + STATUS_GAP <= right_start;
}

/* The battery element: the bolt with the charger in, 2 px before the
 * battery (STATUS_BOLT_ADVANCE); the battery; its percentage e1 after it when `pct_w` > 0; and
 * the chip's padding around them when low. */
static inline int status_battery_w(bool bolt, int pct_w, bool chip)
{
	return (chip ? 2 * STATUS_CHIP_PAD : 0) +
	       (bolt ? STATUS_BOLT_ADVANCE : 0) + ICON_S +
	       (pct_w > 0 ? STATUS_ICON_GAP + pct_w : 0);
}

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

/* How wide `n` elements are placed in a row: their widths and e2 between
 * those shown (0 with none). */
static inline int status_group_w(const int *w, int n)
{
	int total = 0;
	for (int i = 0; i < n; i++)
		if (w[i] > 0)
			total += (total > 0 ? STATUS_GAP : 0) + w[i];
	return total;
}

/* The same centred on `cx` (an odd leftover pixel goes right); its left
 * edge in `*left`. Returns the right edge (`cx` for both with none). */
static inline int status_place_center(const int *w, int n, int cx, int *x,
                                      int *left)
{
	*left = cx - status_group_w(w, n) / 2;
	int right = status_place_left(w, n, *left, x);
	return status_group_w(w, n) > 0 ? right : cx;
}

/* The top of an `h` px block centred on what is left under the bar, or on
 * the whole screen without it. */
static inline int top_center_y(bool bar, int h)
{
	int top = bar ? STATUS_H : 0;
	return top + (SCREEN_H - top - h) / 2;
}

static inline int top_card_y(bool bar)
{
	return bar ? STATUS_H + SP_2 : SP_3;
}

static inline int top_panel_y(bool bar)
{
	return bar ? STATUS_H + SP_2 : SP_4;
}

/* A Settings page's panel (and the manager's card) ends e4 above the
 * screen's bottom; it starts as far under the bar, e4 under its line, so
 * the gaps above and below match. The 12 px it loses come out of its
 * insides: e3 over the title instead of e4, and the page's own gaps. */
static inline int top_page_y(bool bar)
{
	return bar ? STATUS_H + SP_4 : SP_4;
}

static inline int top_page_pad(bool bar)
{
	return bar ? SP_3 : SP_4;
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
