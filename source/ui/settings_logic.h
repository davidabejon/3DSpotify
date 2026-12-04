/* Layout, hit testing, focus and scrolling of the Settings tab. Pure C
 * with no 3DS headers, tested in tests/native_logic_test.c. Every measure
 * comes from theme.h (docs/STYLES.md 4), in whole pixels.
 *
 * Bottom screen, 320 x 240, 8 px side margins:
 *   tabs        0..32   the tab bar (tabs_logic.h)
 *   language   44..76   secondary button: the current language
 *   downloads  88..120  secondary button: the manager, with how many wait
 *   autosync  132..164  secondary button: sync the playlists on start
 *   reconnect 176..208  secondary button
 *   pair      220..252  secondary button: pair another account
 *   sound     264..296  secondary button: stereo or mono
 *   hints     216..240  button bar
 * One button per row, the content width each, SP_3 apart: room for the
 * focus border and the hard shadow between them (4.4). Six do not fit
 * over the button bar: the buttons scroll by pixels between the bars
 * (32..216), following the focus, with a drag (6.9) and an indicator
 * (5.11). The rects below are at scroll 0; settings_item_rect_at moves
 * them. */
#ifndef SETTINGS_LOGIC_H
#define SETTINGS_LOGIC_H

#include "layout.h"
#include "theme.h"

typedef enum {
	SETTINGS_ITEM_NONE = -1,
	/* Focusable with the D-pad and touchable, top to bottom. */
	SETTINGS_ITEM_LANGUAGE,
	SETTINGS_ITEM_DOWNLOADS,
	SETTINGS_ITEM_AUTOSYNC,
	SETTINGS_ITEM_RECONNECT,
	SETTINGS_ITEM_PAIR,
	SETTINGS_ITEM_SOUND,
	SETTINGS_ITEM_COUNT
} settings_item;

/* Button `item` with the list at scroll 0. */
static inline ui_rect settings_item_rect(int item)
{
	ui_rect r = { SP_2, TAB_H + SP_3 + item * (TOUCH_MIN + SP_3),
	              SCREEN_BOTTOM_W - 2 * SP_2, TOUCH_MIN };
	return r;
}

/* Where the buttons scroll: between the tab bar and the button bar. */
static inline int settings_view_top(void)
{
	return TAB_H;
}

static inline int settings_view_bottom(void)
{
	return SCREEN_H - BAR_H;
}

/* How far the buttons scroll: the last one, and SP_3 under it, over the
 * button bar. */
static inline int settings_max_scroll(void)
{
	ui_rect last = settings_item_rect(SETTINGS_ITEM_COUNT - 1);
	int max = last.y + last.h + SP_3 - settings_view_bottom();
	return max > 0 ? max : 0;
}

static inline int settings_clamp_scroll(int scroll)
{
	int max = settings_max_scroll();
	return scroll < 0 ? 0 : scroll > max ? max : scroll;
}

/* Button `item` on screen with the list at `scroll`. */
static inline ui_rect settings_item_rect_at(int item, int scroll)
{
	ui_rect r = settings_item_rect(item);
	r.y -= settings_clamp_scroll(scroll);
	return r;
}

/* The least scroll from `scroll` that shows `focus` whole, SP_3 clear of
 * either bar. */
static inline int settings_scroll_to(int focus, int scroll)
{
	scroll = settings_clamp_scroll(scroll);
	if (focus < 0 || focus >= SETTINGS_ITEM_COUNT)
		return scroll;
	ui_rect r = settings_item_rect(focus);
	int top = r.y - SP_3 - settings_view_top();
	int bottom = r.y + r.h + SP_3 - settings_view_bottom();
	if (scroll > top)
		scroll = top;
	if (scroll < bottom)
		scroll = bottom;
	return settings_clamp_scroll(scroll);
}

static inline ui_rect settings_hints_rect(void)
{
	ui_rect r = { 0, SCREEN_H - BAR_H, SCREEN_BOTTOM_W, BAR_H };
	return r;
}

/* The button under (x, y) with the list at `scroll`, or
 * SETTINGS_ITEM_NONE: only between the bars, where the buttons show. */
static inline settings_item settings_hit_test(int x, int y, int scroll)
{
	if (y < settings_view_top() || y >= settings_view_bottom())
		return SETTINGS_ITEM_NONE;
	for (int i = 0; i < SETTINGS_ITEM_COUNT; i++)
		if (ui_rect_contains(settings_item_rect_at(i, scroll), x, y))
			return (settings_item)i;
	return SETTINGS_ITEM_NONE;
}

/* The scroll indicator (5.11): a track against the right edge between the
 * bars, and a thumb sized and placed in proportion to what shows. */
static inline ui_rect settings_scroll_track(void)
{
	ui_rect r = { SCREEN_BOTTOM_W - SCROLL_W, settings_view_top(), SCROLL_W,
	              settings_view_bottom() - settings_view_top() };
	return r;
}

static inline ui_rect settings_scroll_thumb(int scroll)
{
	ui_rect track = settings_scroll_track();
	int max = settings_max_scroll();
	if (max <= 0)
		return track;
	int h = track.h * track.h / (track.h + max);
	if (h < SCROLL_MIN_H)
		h = SCROLL_MIN_H;
	scroll = settings_clamp_scroll(scroll);
	int travel = track.h - h;
	ui_rect r = { track.x, track.y + (travel * scroll + max / 2) / max,
	              track.w, h };
	return r;
}

/* D-pad focus: `delta` -1 is up, +1 down, stopping at the ends. Anything
 * that is not an item falls back to the first one. */
static inline settings_item settings_focus_move(settings_item focus,
                                                int delta)
{
	int next = (int)focus;
	if (next < 0 || next >= SETTINGS_ITEM_COUNT)
		next = 0;
	next += delta;
	if (next < 0)
		next = 0;
	if (next >= SETTINGS_ITEM_COUNT)
		next = SETTINGS_ITEM_COUNT - 1;
	return (settings_item)next;
}

#endif
