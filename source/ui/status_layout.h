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
 *   about_row_pitch       20       18   the credits' rows */
#ifndef STATUS_LAYOUT_H
#define STATUS_LAYOUT_H

#include "theme.h"

#include <stdbool.h>

#define STATUS_H 20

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
