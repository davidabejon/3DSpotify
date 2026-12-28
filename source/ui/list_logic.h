/* Layout, scrolling, dragging and hit testing of the results view
 * (docs/STYLES.md 5.3, 5.11, 6.6, 6.9 and 7.4). Pure C with no 3DS headers, tested in
 * tests/native_logic_test.c. Whole pixels throughout.
 *
 * Bottom screen, 320 x 240:
 *   tabs      0..32   the tab bar (tabs_logic.h); "1-4 of 24" goes to the
 *                     top screen
 *   rows     36..212  4 rows of ROW_H, SP_1 apart, with SP_1 under the
 *                     tab bar and SP_1 over the button bar: exactly the
 *                     184 px between the bars
 *   scroll  316..320  the scroll indicator, against the right edge
 *   hints   216..240  button bar
 * `scroll` is the pixel offset of the list and the first (possibly cut)
 * visible row is scroll / LIST_PITCH. A drag may leave rows cut at either
 * end; the buttons bring the list back to whole rows (6.6, 6.9).
 * The empty and error states put a message, or a notice, and one button
 * in the same space. */
#ifndef LIST_LOGIC_H
#define LIST_LOGIC_H

#include "layout.h"
#include "theme.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

/* Rows on screen; also how far left/right jump (7.4: RESULTS_PER_PAGE). */
#define RESULTS_PER_PAGE 4
/* From one row to the next. */
#define LIST_PITCH (ROW_H + SP_1)

/* Clamps `selected` into 0..count-1 (0 for an empty list). */
static inline int list_clamp(int selected, int count)
{
	if (count <= 0 || selected < 0)
		return 0;
	return selected >= count ? count - 1 : selected;
}

/* The first visible row once `selected` has to be visible: the list moves
 * just enough (continuous scrolling, 7.4), never past either end. */
static inline int list_scroll(int first, int selected, int count,
                              int visible)
{
	int max_first = count > visible ? count - visible : 0;
	if (selected < first)
		first = selected;
	if (selected >= first + visible)
		first = selected - visible + 1;
	if (first > max_first)
		first = max_first;
	if (first < 0)
		first = 0;
	return first;
}

/* Moves the selection by `delta`, stopping at the ends (the list does not
 * wrap, 6.6). Sets `*bumped` when it was already at the end it moved
 * towards, so the view can show the edge nudge. */
static inline int list_move(int selected, int delta, int count,
                            bool *bumped)
{
	*bumped = false;
	if (count <= 0 || delta == 0)
		return 0;
	int next = selected + delta;
	if (next < 0)
		next = 0;
	if (next > count - 1)
		next = count - 1;
	*bumped = next == selected;
	return next;
}

/* "from-to of count", 1-based; 0-0 for an empty list. */
static inline void list_range(int first, int count, int visible, int *from,
                              int *to)
{
	if (count <= 0) {
		*from = *to = 0;
		return;
	}
	*from = first + 1;
	*to = first + visible < count ? first + visible : count;
}

/* Where the list area starts: under the tab bar. */
static inline int list_top(void)
{
	return TAB_H;
}

/* The area a list lives in: from `top` to the button bar, `rows` whole
 * rows of it. The results, and most lists, have it all (list_frame_full).
 * An album or a playlist leads its rows with its download buttons
 * (list_frame_led): `lead` slots of LIST_PITCH before row 0 that scroll
 * with the rows, so the buttons take a row at the top and none once the
 * list moves down. `scroll` and the first visible slot count the lead;
 * row indices never do. The functions without a frame are the full
 * one's. */
typedef struct {
	int top;
	int rows;
	int lead;
	/* Slots after the last row, which scroll with the rows: the queue's
	 * "Adding similar songs..." */
	int tail;
} list_frame;

static inline list_frame list_frame_full(void)
{
	list_frame f = { TAB_H, RESULTS_PER_PAGE, 0, 0 };
	return f;
}

static inline list_frame list_frame_led(void)
{
	list_frame f = { TAB_H, RESULTS_PER_PAGE, 1, 0 };
	return f;
}

/* The buttons of a led list: as wide as a row and TOUCH_MIN tall, SP_1
 * inside the lead slot (40..72 with the list at the top), scrolled by
 * `scroll` px with the rows. */
static inline ui_rect list_lead_button_rect(int scroll)
{
	ui_rect r = { SP_2, TAB_H + SP_1 + SP_1 - scroll,
	              SCREEN_BOTTOM_W - 2 * SP_2, TOUCH_MIN };
	return r;
}

/* The queue (7.16): its header under the tab bar, and 3 rows under it. */
#define LIST_QUEUE_HEADER_H 36

static inline list_frame list_queue_frame(void)
{
	list_frame f = { TAB_H + LIST_QUEUE_HEADER_H, 3, 0, 0 };
	return f;
}

static inline ui_rect list_queue_header_rect(void)
{
	ui_rect r = { 0, TAB_H, SCREEN_BOTTOM_W, LIST_QUEUE_HEADER_H };
	return r;
}

/* The header's back button, centred in it, and where the stylus takes it:
 * TOUCH_MIN wide, the header's height. */
static inline ui_rect list_queue_back_rect(void)
{
	ui_rect r = { SP_2, TAB_H + (LIST_QUEUE_HEADER_H - SP_6) / 2, SP_6,
	              SP_6 };
	return r;
}

static inline ui_rect list_queue_back_zone(void)
{
	ui_rect r = { 0, TAB_H, SP_2 + TOUCH_MIN, LIST_QUEUE_HEADER_H };
	return r;
}

static inline ui_rect list_hints_rect(void)
{
	ui_rect r = { 0, SCREEN_H - BAR_H, SCREEN_BOTTOM_W, BAR_H };
	return r;
}

/* The row in screen slot `slot` (0..f.rows-1). */
static inline ui_rect list_row_rect_in(list_frame f, int slot)
{
	ui_rect r = { SP_2, f.top + SP_1 + slot * (ROW_H + SP_1),
	              SCREEN_BOTTOM_W - 2 * SP_2, ROW_H };
	return r;
}

static inline ui_rect list_row_rect(int slot)
{
	return list_row_rect_in(list_frame_full(), slot);
}

/* The thumbnail square of a row, SP_1 from its left, top and bottom. */
static inline ui_rect list_thumb_rect(ui_rect row)
{
	ui_rect r = { row.x + SP_1, row.y + SP_1, THUMB_SIZE, THUMB_SIZE };
	return r;
}

/* Where a row's text starts: SP_2 right of the thumbnail. */
static inline int list_text_x(ui_rect row)
{
	return row.x + SP_1 + THUMB_SIZE + SP_2;
}

/* The furthest the list scrolls: its last row at the bottom. */
static inline int list_max_scroll_in(list_frame f, int count)
{
	int slots = count + f.lead + f.tail;
	return slots > f.rows ? (slots - f.rows) * LIST_PITCH : 0;
}

static inline int list_max_scroll(int count)
{
	return list_max_scroll_in(list_frame_full(), count);
}

/* Row `index` of the list scrolled by `scroll` px. It may lie partly or
 * wholly outside the list area; the bars are drawn over it. */
static inline ui_rect list_row_at_in(list_frame f, int index, int scroll)
{
	ui_rect r = list_row_rect_in(f, 0);
	r.y += (index + f.lead) * LIST_PITCH - scroll;
	return r;
}

static inline ui_rect list_row_at(int index, int scroll)
{
	return list_row_at_in(list_frame_full(), index, scroll);
}

/* Whether (x, y) is inside the list area, between the bars: where a drag
 * may start. */
static inline bool list_area_contains_in(list_frame f, int x, int y)
{
	(void)x;
	return y >= f.top && y < SCREEN_H - BAR_H;
}

static inline bool list_area_contains(int x, int y)
{
	return list_area_contains_in(list_frame_full(), x, y);
}

/* The track under (x, y), or -1: inside the list area, rows only, not the
 * gaps between them nor the lead. */
static inline int list_hit_row_in(list_frame f, int x, int y, int scroll,
                                  int count)
{
	if (y < f.top || y >= SCREEN_H - BAR_H)
		return -1;
	int offset = y - list_row_rect_in(f, 0).y + scroll;
	if (offset < 0)
		return -1;
	int index = offset / LIST_PITCH - f.lead;
	if (index < 0 || index >= count)
		return -1;
	return ui_rect_contains(list_row_at_in(f, index, scroll), x, y) ? index
	                                                                : -1;
}

static inline int list_hit_row(int x, int y, int scroll, int count)
{
	return list_hit_row_in(list_frame_full(), x, y, scroll, count);
}

/* The whole slot nearest to `scroll` (the lead counts). */
static inline int list_snap_in(list_frame f, int scroll, int count)
{
	int first = (scroll + LIST_PITCH / 2) / LIST_PITCH;
	int max_first = list_max_scroll_in(f, count) / LIST_PITCH;
	if (first > max_first)
		first = max_first;
	return first < 0 ? 0 : first;
}

static inline int list_snap(int scroll, int count)
{
	return list_snap_in(list_frame_full(), scroll, count);
}

/* The rows wholly inside the list area at `scroll`. With the list resting
 * on whole rows that is f.rows of them; cut at both ends, one fewer. */
static inline void list_full_rows_in(list_frame f, int scroll, int count,
                                     int *from, int *to)
{
	int top = f.top;
	int bottom = SCREEN_H - BAR_H;
	int r0 = list_row_rect_in(f, 0).y;
	/* Row i is whole when r0 + i*P - scroll >= top and its bottom edge
	 * stays above `bottom`. */
	int low = scroll + top - r0;
	*from = (low <= 0 ? 0 : (low + LIST_PITCH - 1) / LIST_PITCH) - f.lead;
	if (*from < 0)
		*from = 0;
	*to = (bottom - ROW_H - r0 + scroll) / LIST_PITCH - f.lead;
	if (*to > count - 1)
		*to = count - 1;
}

static inline void list_full_rows(int scroll, int count, int *from, int *to)
{
	list_full_rows_in(list_frame_full(), scroll, count, from, to);
}

/* Whether row `index` is wholly on screen. A drag can leave the focused
 * row cut or out of view: it keeps the focus anyway (6.9). */
static inline bool list_row_whole_in(list_frame f, int index, int scroll,
                                     int count)
{
	int from, to;
	list_full_rows_in(f, scroll, count, &from, &to);
	return index >= from && index <= to;
}

static inline bool list_row_whole(int index, int scroll, int count)
{
	return list_row_whole_in(list_frame_full(), index, scroll, count);
}

/* The buttons work on whole rows (6.6): from a list left cut by a drag,
 * the first whole slot that shows `selected` with the least movement. The
 * first row brings the lead into view with it: up from there is where
 * the lead's buttons take the focus. */
static inline int list_align_in(list_frame f, int scroll, int selected,
                                int count)
{
	if (selected <= 0)
		return 0;
	return list_scroll(list_snap_in(f, scroll, count), selected + f.lead,
	                   count + f.lead, f.rows);
}

/* The first row on screen, at least partly, with the list's first visible
 * slot at `first`: past the lead. */
static inline int list_first_row_in(list_frame f, int first)
{
	int row = first - f.lead;
	return row < 0 ? 0 : row;
}

static inline int list_align(int scroll, int selected, int count)
{
	return list_align_in(list_frame_full(), scroll, selected, count);
}

/* Dragging the list (6.9): a touch becomes a drag once the stylus has moved
 * DRAG_START px vertically; from then on the list follows it pixel for
 * pixel, without passing either end. */
typedef struct {
	bool down;          /* the stylus is on the list */
	bool dragging;      /* ... and has moved far enough */
	int start_y;
	int start_scroll;
} list_drag;

static inline void list_drag_begin(list_drag *d, int y, int scroll)
{
	d->down = true;
	d->dragging = false;
	d->start_y = y;
	d->start_scroll = scroll;
}

/* True once the touch is a drag. */
static inline bool list_drag_update(list_drag *d, int y)
{
	if (d->down && !d->dragging) {
		int moved = y - d->start_y;
		if (moved >= DRAG_START || moved <= -DRAG_START)
			d->dragging = true;
	}
	return d->dragging;
}

/* The scroll for the stylus at `y`: the list moves with it. */
static inline int list_drag_scroll_in(list_frame f, const list_drag *d, int y,
                                      int count)
{
	int scroll = d->start_scroll - (y - d->start_y);
	int max = list_max_scroll_in(f, count);
	if (scroll > max)
		scroll = max;
	return scroll < 0 ? 0 : scroll;
}

static inline int list_drag_scroll(const list_drag *d, int y, int count)
{
	return list_drag_scroll_in(list_frame_full(), d, y, count);
}

/* Drag inertia (6.9): a list let go of while moving coasts on for
 * FLING_FRAMES, slowing evenly to rest. It tracks the stylus while it is
 * down, gives the px to scroll each frame once it lifts, and the view
 * stops it at either end, on a new touch and on any button. Flicking
 * again the same way soon after adds to the speed it had, so a long list
 * is crossed in a few flicks. */
enum {
	FLING_FRAMES = 16,   /* the one motion over the 8 frames of §8 */
	FLING_MIN = 3,       /* px per frame: slower than this just stops */
	FLING_MAX = 24,      /* one flick */
	FLING_BOOST_MAX = 72,   /* flicks in a row */
	FLING_CARRY = 40,    /* frames a coast's speed is remembered */
	FLING_ONE = 256,     /* fixed point of `speed` */
};

typedef struct {
	int last_y;
	int speed;   /* scroll px per frame, in 1/FLING_ONE */
	int left;    /* frames still to coast; 0 at rest */
	int carry;   /* speed of the coast before this touch */
	int age;     /* frames since that coast ended or was caught */
} list_fling;

static inline void list_fling_stop(list_fling *f)
{
	f->speed = f->left = f->carry = f->age = 0;
}

/* One more frame away from the last coast. */
static inline void list_fling_rest(list_fling *f)
{
	if (f->carry && ++f->age > FLING_CARRY)
		f->carry = 0;
}

/* A new touch at `y`: it stops a coast, remembering its speed. */
static inline void list_fling_begin(list_fling *f, int y)
{
	if (f->left > 0) {
		f->carry = f->speed;
		f->age = 0;
	}
	f->speed = f->left = 0;
	f->last_y = y;
}

/* Each further frame the stylus is down: the speed follows it, half the
 * last frame's and half what came before, so holding still before lifting
 * leaves none. The first movement counts whole: a quick flick lasts only a
 * few frames. */
static inline void list_fling_track(list_fling *f, int y)
{
	int moved = (f->last_y - y) * FLING_ONE;
	f->speed = f->speed ? (f->speed + moved) / 2 : moved;
	f->last_y = y;
	list_fling_rest(f);
}

/* The stylus lifted at the end of a drag. */
static inline void list_fling_release(list_fling *f)
{
	int min = FLING_MIN * FLING_ONE, max = FLING_MAX * FLING_ONE;
	if (f->speed > -min && f->speed < min) {
		list_fling_stop(f);
		return;
	}
	f->speed = f->speed > max ? max : f->speed < -max ? -max : f->speed;
	if ((f->speed > 0 && f->carry > 0) || (f->speed < 0 && f->carry < 0)) {
		int boost = FLING_BOOST_MAX * FLING_ONE;
		f->speed += f->carry;
		f->speed = f->speed > boost ? boost
		         : f->speed < -boost ? -boost : f->speed;
	}
	f->carry = f->age = 0;
	f->left = FLING_FRAMES;
}

static inline bool list_fling_active(const list_fling *f)
{
	return f->left > 0;
}

/* The px to add to the scroll this frame; 0 at rest. */
static inline int list_fling_step(list_fling *f)
{
	if (f->left <= 0)
		return 0;
	int step = f->speed * f->left / (FLING_FRAMES * FLING_ONE);
	/* Never 0 while coasting: the views take that for an end. */
	if (!step)
		step = f->speed > 0 ? 1 : -1;
	if (!--f->left) {
		f->carry = f->speed;
		f->age = 0;
	}
	return step;
}

/* The scroll indicator (5.11): a track against the right edge of the
 * screen, between the bars, and a thumb sized and placed in proportion to
 * the visible part of the list. */
static inline ui_rect list_scroll_track_in(list_frame f)
{
	ui_rect r = { SCREEN_BOTTOM_W - SCROLL_W, f.top, SCROLL_W,
	              SCREEN_H - f.top - BAR_H };
	return r;
}

static inline ui_rect list_scroll_track(void)
{
	return list_scroll_track_in(list_frame_full());
}

static inline ui_rect list_scroll_thumb_in(list_frame f, int scroll,
                                           int count)
{
	ui_rect track = list_scroll_track_in(f);
	int slots = count + f.lead + f.tail;
	if (slots <= f.rows)
		return track;
	int h = track.h * f.rows / slots;
	if (h < SCROLL_MIN_H)
		h = SCROLL_MIN_H;
	int max = list_max_scroll_in(f, count);
	if (scroll < 0)
		scroll = 0;
	if (scroll > max)
		scroll = max;
	int travel = track.h - h;
	ui_rect r = { track.x, track.y + (travel * scroll + max / 2) / max,
	              track.w, h };
	return r;
}

static inline ui_rect list_scroll_thumb(int scroll, int count)
{
	return list_scroll_thumb_in(list_frame_full(), scroll, count);
}

/* Empty and error states: a block from the top of the list area and a
 * button SP_4 under it. The notice fits a title and three lines. */
static inline ui_rect list_notice_rect(void)
{
	ui_rect r = { SP_2, list_top() + SP_4, SCREEN_BOTTOM_W - 2 * SP_2,
	              4 * SP_6 };
	return r;
}

/* A button hugging `content_width` plus SP_3 each side, under the notice;
 * centred when `centered` (a single-message screen, 3.3). */
static inline ui_rect list_action_rect(float content_width, bool centered)
{
	ui_rect notice = list_notice_rect();
	int w = ui_px_ceil(content_width) + 2 * SP_3;
	if (w < TOUCH_MIN)
		w = TOUCH_MIN;
	if (w > notice.w)
		w = notice.w;
	ui_rect r = { centered ? (SCREEN_BOTTOM_W - w) / 2 : SP_2,
	              notice.y + notice.h + SP_4, w, TOUCH_MIN };
	return r;
}

/* Nothing searched yet with recent searches to suggest: the search button
 * centred at the top, then a label and one row per recent query, all
 * clear of the button bar. */
static inline ui_rect list_idle_button_rect(float content_width)
{
	ui_rect r = list_action_rect(content_width, true);
	r.y = list_top() + SP_2;
	return r;
}

/* The vertical centre of the "Recent searches" label. */
static inline int list_recent_label_cy(void)
{
	return list_top() + SP_2 + TOUCH_MIN + SP_2 + SP_2;
}

/* Recent query `i` (0 for the newest). */
static inline ui_rect list_recent_rect(int i)
{
	ui_rect r = { SP_2, list_recent_label_cy() + SP_2 + SP_1 +
	                    i * (TOUCH_MIN + SP_1),
	              SCREEN_BOTTOM_W - 2 * SP_2, TOUCH_MIN };
	return r;
}

/* Centred, SP_2 above the button bar (5.9). */
static inline ui_rect list_bubble_rect(float content_width)
{
	int w = ui_px_ceil(content_width) + 2 * SP_3;
	if (w > SCREEN_BOTTOM_W - 2 * SP_2)
		w = SCREEN_BOTTOM_W - 2 * SP_2;
	ui_rect r = { (SCREEN_BOTTOM_W - w) / 2,
	              SCREEN_H - BAR_H - SP_2 - BUBBLE_H, w, BUBBLE_H };
	return r;
}

/* An announcement (5.9): a card floating SP_2 above where the bubbles
 * and Home's "Show more" sit (176..208), so it covers neither: 128..168,
 * SP_4 in from the sides, narrower than a row. Its countdown takes the
 * top right corner; the icon and the text are centred both ways. */
#define ANNOUNCE_CARD_H 40

static inline ui_rect list_announce_rect(void)
{
	int bottom = SCREEN_H - BAR_H - SP_2 - TOUCH_MIN - SP_2;
	ui_rect r = { SP_4, bottom - ANNOUNCE_CARD_H,
	              SCREEN_BOTTOM_W - 2 * SP_4, ANNOUNCE_CARD_H };
	return r;
}

/* Two bubbles may show at once (5.9): the search's and the language's.
 * Slot 0 is list_bubble_rect; slot 1 stacks SP_2 above it, its shadow
 * included. */
static inline ui_rect list_bubble_slot_rect(float content_width, int slot)
{
	ui_rect r = list_bubble_rect(content_width);
	r.y -= slot * (BUBBLE_H + SHADOW_OFF + SP_2);
	return r;
}

/* Long lists keep only a window of `window` rows ready (their text and
 * covers), from `base`. The window moves when the rows on screen, from
 * `first` (the peek row of a drag included), come within LIST_WINDOW_MARGIN
 * of either end of it, and it then centres on them; a list that fits is
 * always the window from 0. Returns the (possibly unchanged) base. */
#define LIST_WINDOW_MARGIN 2

static inline int list_window_base(int base, int first, int count,
                                   int window)
{
	if (count <= window)
		return 0;
	int shown = RESULTS_PER_PAGE + 1;
	int max_base = count - window;
	if (base > max_base)
		base = max_base;
	if (base < 0)
		base = 0;
	bool low = base > 0 && first < base + LIST_WINDOW_MARGIN;
	bool high = base < max_base &&
	            first + shown > base + window - LIST_WINDOW_MARGIN;
	if (!low && !high && first >= base && first + shown <= base + window)
		return base;
	int centred = first - (window - shown) / 2;
	return centred < 0 ? 0 : centred > max_base ? max_base : centred;
}

/* "m:ss" for a duration; negative durations show as 0:00. */
static inline void list_format_duration(int duration_ms, char *out,
                                        size_t outlen)
{
	int seconds = duration_ms > 0 ? duration_ms / 1000 : 0;
	snprintf(out, outlen, "%d:%02d", seconds / 60, seconds % 60);
}

#endif
