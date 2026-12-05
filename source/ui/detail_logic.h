/* Layout, hit testing and focus of the track detail (STYLES.md 7.10).
 * Pure C with no 3DS headers, tested in
 * tests/native_logic_test.c.
 *
 * A column of full-width buttons of TOUCH_MIN, SP_3 apart and from the tab
 * bar: room for each one's focus border and shadow (4.4):
 *   tabs        0..32    the tab bar (tabs_logic.h)
 *   play       44..76    primary button
 *   download   88..120   secondary button: the track's download, as it is
 *   artist    132..164   secondary button: "Artist: <name>"
 *   album     176..208   secondary button: "Album: <name>"
 *   hints     216..240   button bar
 * Artist and album are disabled (6.1) when the track does not name them,
 * the download while it is queued or under way: the D-pad skips them and
 * touching them does nothing. */
#ifndef DETAIL_LOGIC_H
#define DETAIL_LOGIC_H

#include "layout.h"
#include "list_logic.h"
#include "theme.h"

#include <stdbool.h>

typedef enum {
	DETAIL_BUTTON_NONE = -1,
	DETAIL_BUTTON_PLAY,
	DETAIL_BUTTON_DOWNLOAD,
	DETAIL_BUTTON_ARTIST,
	DETAIL_BUTTON_ALBUM,
	DETAIL_BUTTON_COUNT
} detail_button;

/* Whether a paged list wants its next page: the last row on screen
 * (`first` + `visible` - 1) is within `ahead` rows of the last loaded, or
 * the focus is. */
static inline bool detail_wants_more(int first, int selected, int visible,
                                     int count, int ahead)
{
	int last_shown = first + visible - 1;
	if (selected > last_shown)
		last_shown = selected;
	return count <= 0 || last_shown >= count - 1 - ahead;
}

static inline ui_rect detail_button_rect(int button)
{
	ui_rect r = { SP_2, TAB_H + SP_3 + button * (TOUCH_MIN + SP_3),
	              SCREEN_BOTTOM_W - 2 * SP_2, TOUCH_MIN };
	return r;
}

static inline ui_rect detail_hints_rect(void)
{
	ui_rect r = { 0, SCREEN_H - BAR_H, SCREEN_BOTTOM_W, BAR_H };
	return r;
}

/* The enabled button under (x, y), or DETAIL_BUTTON_NONE. */
static inline detail_button detail_hit_test(int x, int y,
                                            const bool enabled[DETAIL_BUTTON_COUNT])
{
	for (int i = 0; i < DETAIL_BUTTON_COUNT; i++)
		if (enabled[i] && ui_rect_contains(detail_button_rect(i), x, y))
			return (detail_button)i;
	return DETAIL_BUTTON_NONE;
}

/* D-pad focus: `delta` -1 is up, +1 down, to the next enabled button that
 * way, staying put when there is none. A focus that is not an enabled
 * button falls back to Play, which always is. */
static inline detail_button detail_focus_move(detail_button focus, int delta,
                                              const bool enabled[DETAIL_BUTTON_COUNT])
{
	if (focus < 0 || focus >= DETAIL_BUTTON_COUNT || !enabled[focus])
		return DETAIL_BUTTON_PLAY;
	if (delta == 0)
		return focus;
	for (int i = (int)focus + delta; i >= 0 && i < DETAIL_BUTTON_COUNT;
	     i += delta)
		if (enabled[i])
			return (detail_button)i;
	return focus;
}

/* The buttons leading an album's or playlist's list (STYLES.md 7.11), in
 * its lead slot (list_lead_button_rect), scrolled with the rows by
 * `scroll` px: one at its full width (download it), or two side by side
 * once it is on the card -- sync on the left, 200 px, and delete on the
 * right, SP_2 apart:
 *   left    8..208
 *   right 216..312 */
typedef enum {
	HEADER_NONE = -1,     /* the list has the focus */
	HEADER_LEFT,          /* the only button, or the left of two */
	HEADER_RIGHT,
	HEADER_SLOTS
} detail_header_slot;

#define DETAIL_HEADER_LEFT_W 200

static inline ui_rect detail_header_rect(int slot, bool two, int scroll)
{
	ui_rect r = list_lead_button_rect(scroll);
	if (!two)
		return r;
	if (slot == HEADER_LEFT) {
		r.w = DETAIL_HEADER_LEFT_W;
	} else {
		r.x += DETAIL_HEADER_LEFT_W + SP_2;
		r.w -= DETAIL_HEADER_LEFT_W + SP_2;
	}
	return r;
}

/* The enabled button under (x, y), or HEADER_NONE. With one button only
 * `enabled[HEADER_LEFT]` counts. Scrolled under the tab bar, a button
 * answers only on the part still between the bars. */
static inline detail_header_slot detail_header_hit(int x, int y, bool two,
                                                   int scroll,
                                                   const bool enabled[HEADER_SLOTS])
{
	if (y < TAB_H || y >= SCREEN_H - BAR_H)
		return HEADER_NONE;
	for (int i = 0; i < (two ? HEADER_SLOTS : 1); i++)
		if (enabled[i] &&
		    ui_rect_contains(detail_header_rect(i, two, scroll), x, y))
			return (detail_header_slot)i;
	return HEADER_NONE;
}

/* The D-pad between the list and the buttons over it: up from the first
 * row reaches the left button, or the right one when the left is disabled;
 * left and right move between the two; down goes back to the list, where
 * the focus was. `dx` and `dy` are -1, 0 or +1; `selected` is the focused
 * row. A disabled button (6.1) is never focused: with both at 0, a button
 * that has become disabled hands the focus to the other, or to the list.
 * Returns where the focus is after the move. */
static inline detail_header_slot detail_header_focus(detail_header_slot on,
                                                     int selected, int dx,
                                                     int dy,
                                                     const bool enabled[HEADER_SLOTS])
{
	if (on == HEADER_NONE) {
		if (dy >= 0 || selected > 0)
			return HEADER_NONE;
		return enabled[HEADER_LEFT] ? HEADER_LEFT
		     : enabled[HEADER_RIGHT] ? HEADER_RIGHT : HEADER_NONE;
	}
	if (dy > 0)
		return HEADER_NONE;
	detail_header_slot other = on == HEADER_LEFT ? HEADER_RIGHT : HEADER_LEFT;
	if (!enabled[on])
		return enabled[other] ? other : HEADER_NONE;
	if ((on == HEADER_LEFT && dx > 0) || (on == HEADER_RIGHT && dx < 0))
		return enabled[other] ? other : on;
	return on;
}

#endif
