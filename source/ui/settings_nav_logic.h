/* Layout, hit testing, focus, scrolling and the stack of pages of the
 * Settings tab (docs/STYLES.md 7.8). Pure C with no 3DS headers, tested in
 * tests/native_logic_test.c. Every measure comes from theme.h, in whole
 * pixels.
 *
 * Bottom screen, 320 x 240, between the tab bar (0..32) and the button
 * bar (216..240):
 *   root       the categories as list rows (ROW_H, list_logic.h): four
 *              fit, from y 36, exactly like any list
 *   a page     its header (TOUCH_MIN) from y 36: a square back button of
 *              SP_6, which takes the focus above the first row, and the
 *              page's name in t_titulo, over a 1 px rule across at y 70;
 *              then its rows: settings rows of TOUCH_MIN, section
 *              titles of SP_6; SP_1 between any two and over the button
 *              bar, so four rows fit whole under the header
 *              (36 + 32 + 4 + 4 * 36 = 216)
 * Longer pages scroll by pixels between the bars, the header with them
 * (it is their first element), following the focus, with a drag (6.9) and
 * an indicator (5.11). The rects below are on screen at `scroll`.
 *
 * Settings is a stack of pages: the root, a category, and a picker or the
 * downloads manager over it. Each level keeps its focus and its scroll,
 * so going back finds the row it was left from. */
#ifndef SETTINGS_NAV_LOGIC_H
#define SETTINGS_NAV_LOGIC_H

#include "layout.h"
#include "settings_model.h"
#include "theme.h"

#include <stdbool.h>

/* What a tap hit, other than a row. The back button is also where the
 * focus may be, above the first row. */
enum { SETTINGS_HIT_NONE = -1, SETTINGS_HIT_BACK = -2 };
#define SETTINGS_FOCUS_BACK SETTINGS_HIT_BACK

/* The back button's side: smaller than a row, so the name leads. */
#define SETTINGS_BACK_SIZE SP_6

/* Root, category, and a picker or the manager. */
#define SETTINGS_DEPTH 3

/* --- A page's rows ----------------------------------------------------- */

/* What the layout needs of a page: whether it has a header, and the kind
 * of each row. */
typedef struct {
	bool header;
	int count;
	settings_kind kind[SETTINGS_PAGE_MAX];
} settings_layout;

/* Every page but the root starts with its header, a link back (5.19). */
static inline bool settings_has_header(settings_page page)
{
	return page != SETTINGS_PAGE_ROOT;
}

/* `page`'s rows; a picker's are the options of `choice`. */
static inline settings_layout settings_layout_of(settings_page page,
                                                 settings_id choice)
{
	settings_layout l = { settings_has_header(page), 0, { 0 } };
	if (page == SETTINGS_PAGE_PICKER) {
		l.count = settings_choice_count(choice);
		if (l.count > SETTINGS_PAGE_MAX)
			l.count = SETTINGS_PAGE_MAX;
		for (int i = 0; i < l.count; i++)
			l.kind[i] = SETTINGS_KIND_RADIO;
		return l;
	}
	int n;
	const settings_entry *e = settings_page_entries(page, &n);
	l.count = n > SETTINGS_PAGE_MAX ? SETTINGS_PAGE_MAX : n;
	for (int i = 0; i < l.count; i++)
		l.kind[i] = e[i].kind;
	return l;
}

/* Whether row `i` takes the focus: not a section's title, nor one whose
 * bit is set in `disabled` (6.1). */
static inline bool settings_focusable(const settings_layout *l, int i,
                                      unsigned disabled)
{
	return i >= 0 && i < l->count &&
	       l->kind[i] != SETTINGS_KIND_HEADER && !(disabled & (1u << i));
}

static inline int settings_row_h(settings_kind kind)
{
	switch (kind) {
	case SETTINGS_KIND_CATEGORY:
		return ROW_H;
	case SETTINGS_KIND_HEADER:
		return SP_6;
	default:
		return TOUCH_MIN;
	}
}

/* --- Layout ------------------------------------------------------------ */

static inline int settings_view_top(void)
{
	return TAB_H;
}

static inline int settings_view_bottom(void)
{
	return SCREEN_H - BAR_H;
}

static inline ui_rect settings_header_rect_at(int scroll)
{
	ui_rect r = { SP_2, TAB_H + SP_1 - scroll, SCREEN_BOTTOM_W - 2 * SP_2,
	              TOUCH_MIN };
	return r;
}

/* Inside the header (5.19): the back button, a square of
 * SETTINGS_BACK_SIZE centred on the header's height; where a tap on it
 * counts, a TOUCH_MIN square (4.4) that stops short of the name; the name
 * SP_3 after the button, as wide as what is left; and the rule, SP_1 / 2
 * under the header, between it and the first row. */
static inline ui_rect settings_header_back_rect(ui_rect header)
{
	ui_rect r = { header.x, header.y + (header.h - SETTINGS_BACK_SIZE) / 2,
	              SETTINGS_BACK_SIZE, SETTINGS_BACK_SIZE };
	return r;
}

static inline ui_rect settings_header_back_hit_rect(ui_rect header)
{
	ui_rect r = { header.x, header.y, TOUCH_MIN, header.h };
	return r;
}

static inline int settings_header_title_x(ui_rect header)
{
	ui_rect back = settings_header_back_rect(header);
	return back.x + back.w + SP_3;
}

static inline int settings_header_title_w(ui_rect header)
{
	return header.x + header.w - settings_header_title_x(header);
}

static inline ui_rect settings_header_rule_rect(ui_rect header)
{
	ui_rect r = { header.x, header.y + header.h + SP_1 / 2, header.w,
	              OUTLINE_W };
	return r;
}

/* Where the first row starts at scroll 0. */
static inline int settings_first_y(const settings_layout *l)
{
	int y = TAB_H + SP_1;
	if (l->header)
		y += TOUCH_MIN + SP_1;
	return y;
}

/* Row `i` at scroll 0. */
static inline ui_rect settings_row_rect(const settings_layout *l, int i)
{
	int y = settings_first_y(l);
	for (int j = 0; j < i && j < l->count; j++)
		y += settings_row_h(l->kind[j]) + SP_1;
	settings_kind kind = i >= 0 && i < l->count ? l->kind[i]
	                                            : SETTINGS_KIND_ACTION;
	ui_rect r = { SP_2, y, SCREEN_BOTTOM_W - 2 * SP_2, settings_row_h(kind) };
	return r;
}

/* How far the page scrolls: its last row SP_1 over the button bar. */
static inline int settings_max_scroll(const settings_layout *l)
{
	int end = settings_first_y(l) - SP_1;
	if (l->count > 0) {
		ui_rect last = settings_row_rect(l, l->count - 1);
		end = last.y + last.h;
	}
	int max = end + SP_1 - settings_view_bottom();
	return max > 0 ? max : 0;
}

static inline int settings_clamp_scroll(const settings_layout *l, int scroll)
{
	int max = settings_max_scroll(l);
	return scroll < 0 ? 0 : scroll > max ? max : scroll;
}

/* Row `i` on screen with the page at `scroll`. */
static inline ui_rect settings_row_rect_at(const settings_layout *l, int i,
                                           int scroll)
{
	ui_rect r = settings_row_rect(l, i);
	r.y -= settings_clamp_scroll(l, scroll);
	return r;
}

/* The least scroll from `scroll` that shows `focus` whole, SP_1 clear of
 * either bar. A section's title right above it comes along, and the first
 * row brings the page's header too. */
static inline int settings_scroll_to(const settings_layout *l, int focus,
                                     int scroll)
{
	scroll = settings_clamp_scroll(l, scroll);
	/* The back button is at the very top. */
	if (focus == SETTINGS_FOCUS_BACK && l->header)
		return 0;
	if (focus < 0 || focus >= l->count)
		return scroll;
	int from = focus;
	while (from > 0 && l->kind[from - 1] == SETTINGS_KIND_HEADER)
		from--;
	int top = from == 0 ? 0
	          : settings_row_rect(l, from).y - SP_1 - settings_view_top();
	ui_rect r = settings_row_rect(l, focus);
	int bottom = r.y + r.h + SP_1 - settings_view_bottom();
	if (scroll > top)
		scroll = top;
	if (scroll < bottom)
		scroll = bottom;
	return settings_clamp_scroll(l, scroll);
}

/* What is under (x, y) with the page at `scroll`: a row's index, the
 * back button (SETTINGS_HIT_BACK) or SETTINGS_HIT_NONE. Only between the
 * bars, where the page shows; the page's name and a section's title are no
 * target. */
static inline int settings_hit_test(const settings_layout *l, int x, int y,
                                    int scroll)
{
	if (y < settings_view_top() || y >= settings_view_bottom())
		return SETTINGS_HIT_NONE;
	scroll = settings_clamp_scroll(l, scroll);
	if (l->header &&
	    ui_rect_contains(settings_header_back_hit_rect(
	                         settings_header_rect_at(scroll)), x, y))
		return SETTINGS_HIT_BACK;
	for (int i = 0; i < l->count; i++)
		if (l->kind[i] != SETTINGS_KIND_HEADER &&
		    ui_rect_contains(settings_row_rect_at(l, i, scroll), x, y))
			return i;
	return SETTINGS_HIT_NONE;
}

static inline ui_rect settings_hints_rect(void)
{
	ui_rect r = { 0, SCREEN_H - BAR_H, SCREEN_BOTTOM_W, BAR_H };
	return r;
}

/* The scroll indicator (5.11): a track against the right edge between the
 * bars, and a thumb sized and placed in proportion to what shows. */
static inline ui_rect settings_scroll_track(void)
{
	ui_rect r = { SCREEN_BOTTOM_W - SCROLL_W, settings_view_top(), SCROLL_W,
	              settings_view_bottom() - settings_view_top() };
	return r;
}

static inline ui_rect settings_scroll_thumb(const settings_layout *l,
                                            int scroll)
{
	ui_rect track = settings_scroll_track();
	int max = settings_max_scroll(l);
	if (max <= 0)
		return track;
	int h = track.h * track.h / (track.h + max);
	if (h < SCROLL_MIN_H)
		h = SCROLL_MIN_H;
	scroll = settings_clamp_scroll(l, scroll);
	int travel = track.h - h;
	ui_rect r = { track.x, track.y + (travel * scroll + max / 2) / max,
	              track.w, h };
	return r;
}

/* --- Focus ------------------------------------------------------------- */

/* The first row that takes the focus, or -1. */
static inline int settings_first_focus(const settings_layout *l,
                                       unsigned disabled)
{
	for (int i = 0; i < l->count; i++)
		if (settings_focusable(l, i, disabled))
			return i;
	return -1;
}

/* D-pad focus: `delta` -1 is up, +1 down, to the next row that takes the
 * focus, stopping at the ends (6.6, no wrapping); `*bumped` when there was
 * none further, for the edge nudge. On a page with a header, up from the
 * first row reaches the back button (SETTINGS_FOCUS_BACK), the top end. A
 * focus that is neither goes to the first row. */
static inline int settings_focus_move(const settings_layout *l, int focus,
                                      int delta, unsigned disabled,
                                      bool *bumped)
{
	*bumped = false;
	if (focus == SETTINGS_FOCUS_BACK && l->header) {
		if (delta <= 0) {
			*bumped = delta < 0;
			return focus;
		}
		int first = settings_first_focus(l, disabled);
		*bumped = first < 0;
		return first < 0 ? focus : first;
	}
	if (!settings_focusable(l, focus, disabled))
		return settings_first_focus(l, disabled);
	if (delta == 0)
		return focus;
	int step = delta < 0 ? -1 : 1;
	for (int i = focus + step; i >= 0 && i < l->count; i += step)
		if (settings_focusable(l, i, disabled))
			return i;
	if (step < 0 && l->header)
		return SETTINGS_FOCUS_BACK;
	*bumped = true;
	return focus;
}

/* Left and right on a choice: the option before or after, stopping at the
 * ends (no wrapping); `*bumped` at an end. */
static inline int settings_choice_step(int value, int delta, int count,
                                       bool *bumped)
{
	*bumped = false;
	if (count <= 0)
		return 0;
	int next = value + (delta < 0 ? -1 : delta > 0 ? 1 : 0);
	if (next < 0)
		next = 0;
	if (next > count - 1)
		next = count - 1;
	*bumped = next == value;
	return next;
}

/* --- The stack of pages ------------------------------------------------ */

typedef struct {
	settings_page page[SETTINGS_DEPTH];
	int focus[SETTINGS_DEPTH];
	int scroll[SETTINGS_DEPTH];
	int depth;           /* the level on screen: 0 is the root */
	settings_id choice;  /* the choice a picker on the stack belongs to */
} settings_nav;

static inline void settings_nav_reset(settings_nav *n)
{
	n->depth = 0;
	n->page[0] = SETTINGS_PAGE_ROOT;
	n->focus[0] = 0;
	n->scroll[0] = 0;
	n->choice = SETTINGS_ID_NONE;
}

static inline settings_page settings_nav_page(const settings_nav *n)
{
	return n->page[n->depth];
}

/* The rows of the page on screen. */
static inline settings_layout settings_nav_layout(const settings_nav *n)
{
	return settings_layout_of(settings_nav_page(n), n->choice);
}

/* Opens `page` over the one on screen, the focus on row `focus` and
 * scrolled to show it; false when the stack is full. The level below
 * keeps its focus and scroll. */
static inline bool settings_nav_push(settings_nav *n, settings_page page,
                                     int focus)
{
	if (n->depth + 1 >= SETTINGS_DEPTH)
		return false;
	n->depth++;
	n->page[n->depth] = page;
	n->focus[n->depth] = focus;
	settings_layout l = settings_nav_layout(n);
	n->scroll[n->depth] = settings_scroll_to(&l, focus, 0);
	return true;
}

/* The options of `choice`, the focus on the current one, `value`. */
static inline bool settings_nav_open_picker(settings_nav *n,
                                            settings_id choice, int value)
{
	settings_id before = n->choice;
	n->choice = choice;
	if (settings_nav_push(n, SETTINGS_PAGE_PICKER, value))
		return true;
	n->choice = before;
	return false;
}

/* Back one level, to the row it was left from; false on the root. */
static inline bool settings_nav_pop(settings_nav *n)
{
	if (n->depth == 0)
		return false;
	if (n->page[n->depth] == SETTINGS_PAGE_PICKER)
		n->choice = SETTINGS_ID_NONE;
	n->depth--;
	return true;
}

/* Leaving the tab closes a picker: coming back to a list of options left
 * open days ago is confusing. Pages and the manager stay. */
static inline void settings_nav_leave_tab(settings_nav *n)
{
	if (settings_nav_page(n) == SETTINGS_PAGE_PICKER)
		settings_nav_pop(n);
}

#endif
