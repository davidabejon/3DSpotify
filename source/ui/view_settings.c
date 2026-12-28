#include "view_settings.h"

#include "draw.h"
#include "icons.h"
#include "lang.h"
#include "list_logic.h"
#include "press_logic.h"
#include "settings_nav_logic.h"
#include "tabbar.h"
#include "theme.h"
#include "ui_font.h"

#include <citro2d.h>

#include <stdio.h>
#include <string.h>

/* The page on screen's text: its header, a label and a value per row, and
 * the button bar. Only the visible page is parsed, so it does not grow
 * with the number of options. */
#define TEXT_GLYPHS 1024
/* A display name whole (about_account's), cut by the row with "...". */
#define SUMMARY_SIZE 128
/* A confirmation waits twice as long as a notice (5.9), as the
 * manager's. */
#define CONFIRM_FRAMES (2 * BUBBLE_SHOW)

/* The button bar (STYLES.md 5.6); left and right only on a choice. */
enum { GLYPH_A, GLYPH_B, GLYPH_DPAD, GLYPH_COUNT };
static const char *const glyph_letters[GLYPH_COUNT] = { "A", "B", "" };
static const u32 glyph_colors[GLYPH_COUNT] = { COL_BTN_A, COL_BTN_B, 0 };
/* What A says, by the focused row's kind; B always goes back. */
enum { HINT_OPEN, HINT_CHOOSE, HINT_TURN_ON, HINT_TURN_OFF, HINT_BACK,
       HINT_CHANGE, HINT_SCROLL, HINT_CLOSE, HINT_COUNT };
static const str_id hint_ids[HINT_COUNT] = {
	STR_HINT_OPEN, STR_HINT_CHOOSE, STR_HINT_TURN_ON, STR_HINT_TURN_OFF,
	STR_HINT_BACK, STR_HINT_CHANGE, STR_HINT_SCROLL, STR_HINT_CLOSE
};

/* The back button as a touch target, beside the rows' indices. */
#define TARGET_HEADER SETTINGS_PAGE_MAX

static C2D_TextBuf text_buf, scratch_buf, bubble_buf;
static C2D_Text bubble_text;
static C2D_Text header_text, chevron_text;
static C2D_Text label_text[SETTINGS_PAGE_MAX], value_text[SETTINGS_PAGE_MAX];
static bool has_value[SETTINGS_PAGE_MAX];
static C2D_Text letter_text[GLYPH_COUNT], hint_text[HINT_COUNT];

/* What main.c says; `values_gen` moves whenever any of it changes. */
static int values[SETTINGS_ID_COUNT];
static char summaries[SETTINGS_ID_COUNT][SUMMARY_SIZE];
static unsigned values_gen;

/* What the text was parsed for. */
static bool parsed;
static lang_id parsed_lang;
static settings_page parsed_page;
static settings_id parsed_choice;
static unsigned parsed_gen;

static settings_nav nav;
static list_drag drag;
static list_fling fling;   /* coasting after a drag (6.9) */
/* The focus as the stylus came down: a press focuses its row, but a drag
 * is no choice and leaves it where it was. */
static int drag_focus;
static press_state press_row[SETTINGS_PAGE_MAX];
static press_state press_header;
static press_state press_glyph[GLYPH_COUNT];
static touch_track touch = { -1 };
/* The focused row's nudge at an end (6.6): up and down the page, or left
 * and right through a choice's options. */
static int edge_frames, edge_dir;
static bool edge_across;

/* What waits for its press to be seen: opening a row, or going back. */
typedef enum { STEP_NONE, STEP_OPEN, STEP_BACK } settings_step;
static settings_step pending;
static int pending_row;
static const press_state *pending_press;

/* The bubble (5.9): the language SELECT chose, when its row is not on
 * screen, or the second A an action waits for, on `armed_row`. */
static int bubble_frames = -1;
static str_id bubble_id = STR_COUNT;
static int armed_row = -1;
static str_id parsed_bubble = STR_COUNT;
static lang_id bubble_lang = LANG_COUNT;

/* The release's notes are open on the top screen (main.c reads them):
 * the bar says how to scroll and close them. */
static bool reading;

typedef struct {
	settings_page page;
	settings_id choice;
	str_id bubble;
	int focus, scroll, edge;
	bool edge_across;
	unsigned rows;          /* pressed rows, a bit each */
	bool header;
	bool glyph[GLYPH_COUNT];
	bool reading;
} settings_look;
static settings_look drawn;
static bool drawn_valid;

bool view_settings_init(void)
{
	text_buf = C2D_TextBufNew(TEXT_GLYPHS);
	scratch_buf = C2D_TextBufNew(UI_FIELD_SIZE);
	bubble_buf = C2D_TextBufNew(UI_FIELD_SIZE);
	settings_nav_reset(&nav);
	return text_buf != NULL && scratch_buf != NULL && bubble_buf != NULL;
}

void view_settings_exit(void)
{
	if (text_buf)
		C2D_TextBufDelete(text_buf);
	if (scratch_buf)
		C2D_TextBufDelete(scratch_buf);
	if (bubble_buf)
		C2D_TextBufDelete(bubble_buf);
	text_buf = scratch_buf = bubble_buf = NULL;
}

/* Nothing pressed, dragged or waiting: a page shows, or shows again. */
static void reset_input(void)
{
	for (int i = 0; i < SETTINGS_PAGE_MAX; i++)
		press_reset(&press_row[i]);
	press_reset(&press_header);
	for (int i = 0; i < GLYPH_COUNT; i++)
		press_reset(&press_glyph[i]);
	touch.target = -1;
	drag.down = drag.dragging = false;
	list_fling_stop(&fling);
	edge_frames = 0;
	pending = STEP_NONE;
	pending_press = NULL;
	bubble_frames = -1;
	armed_row = -1;
	drawn_valid = false;
}

void view_settings_reset(void)
{
	settings_nav_reset(&nav);
	reset_input();
}

void view_settings_enter(void)
{
	reset_input();
	settings_layout l = settings_nav_layout(&nav);
	nav.scroll[nav.depth] = settings_scroll_to(&l, nav.focus[nav.depth],
	                                           nav.scroll[nav.depth]);
}

/* --- Values ------------------------------------------------------------ */

static bool valid_id(settings_id id)
{
	return (unsigned)id < SETTINGS_ID_COUNT;
}

void view_settings_set_value(settings_id id, int value)
{
	if (valid_id(id) && values[id] != value) {
		values[id] = value;
		values_gen++;
	}
}

void view_settings_set_summary(settings_id id, const char *text)
{
	if (!valid_id(id))
		return;
	if (!text)
		text = "";
	if (strncmp(summaries[id], text, SUMMARY_SIZE - 1) == 0)
		return;
	snprintf(summaries[id], SUMMARY_SIZE, "%s", text);
	values_gen++;
}

static int value_of(settings_id id)
{
	if (id == SETTINGS_ID_LANGUAGE)
		return (int)lang_get();
	return valid_id(id) ? values[id] : 0;
}

/* What a row shows on its right, NULL for nothing: a choice's option, a
 * navigation row's summary. A category shows its state when main.c gives
 * one (the account), else what it holds when it says (its options, set
 * once and seldom looked at), else its first row's (the queue). */
static const char *row_value(const settings_entry *e)
{
	switch (e->kind) {
	case SETTINGS_KIND_CATEGORY: {
		if (summaries[e->id][0])
			return summaries[e->id];
		if (e->desc != STR_COUNT)
			return tr(e->desc);
		int n;
		const settings_entry *first = settings_page_entries(e->target, &n);
		return n > 0 && first[0].kind != SETTINGS_KIND_CATEGORY
		       ? row_value(&first[0]) : NULL;
	}
	case SETTINGS_KIND_CHOICE:
		/* Its summary, when main.c gives one, says more than the
		 * option: the sleep timer's time left. */
		if (summaries[e->id][0])
			return summaries[e->id];
		return settings_choice_label(e->id, value_of(e->id));
	case SETTINGS_KIND_NAV:
		return summaries[e->id][0] ? summaries[e->id] : NULL;
	default:
		return NULL;
	}
}

/* --- The page on screen ------------------------------------------------ */

static settings_page page(void)
{
	return settings_nav_page(&nav);
}

static int *focus_ref(void)
{
	return &nav.focus[nav.depth];
}

static int *scroll_ref(void)
{
	return &nav.scroll[nav.depth];
}

/* Row `i` of the page on screen; NULL for a picker's options. */
static const settings_entry *entry(int i)
{
	int n;
	const settings_entry *e = settings_page_entries(page(), &n);
	return e && i >= 0 && i < n ? &e[i] : NULL;
}

/* No row is disabled yet; one that needs a connection would be. */
static unsigned disabled_rows(void)
{
	return 0;
}

/* The focus is on the page's back button. */
static bool focus_on_back(const settings_layout *l, int focus)
{
	return l->header && focus == SETTINGS_FOCUS_BACK;
}

/* A new page on screen: its own focus and scroll, nothing pressed. */
static void page_changed(void)
{
	reset_input();
	settings_layout l = settings_nav_layout(&nav);
	if (!settings_focusable(&l, *focus_ref(), disabled_rows()) &&
	    !focus_on_back(&l, *focus_ref()))
		*focus_ref() = settings_first_focus(&l, disabled_rows());
	*scroll_ref() = settings_scroll_to(&l, *focus_ref(), *scroll_ref());
}

static void open_page(settings_page target, int focus)
{
	if (settings_nav_push(&nav, target, focus))
		page_changed();
}

static void go_up(void)
{
	if (settings_nav_pop(&nav))
		page_changed();
}

void view_settings_leave(void)
{
	settings_nav_leave_tab(&nav);
}

bool view_settings_at_root(void)
{
	return nav.depth == 0;
}

bool view_settings_in_manager(void)
{
	return page() == SETTINGS_PAGE_MANAGER;
}

bool view_settings_in_updates(void)
{
	return page() == SETTINGS_PAGE_UPDATES;
}

void view_settings_set_reading(bool on)
{
	reading = on;
}

void view_settings_close_manager(void)
{
	if (view_settings_in_manager())
		go_up();
}

/* --- Text -------------------------------------------------------------- */

static void parse(C2D_Text *text, const char *string)
{
	ui_parse(text, text_buf, string);
	C2D_TextOptimize(text);
}

static void parse_fitted(C2D_Text *text, const char *string, float scale,
                         int width)
{
	ui_parse_fitted(text, text_buf, scratch_buf, string, scale, width);
}

static str_id page_title(void)
{
	if (page() == SETTINGS_PAGE_PICKER) {
		const settings_entry *e = settings_find(nav.choice, NULL);
		return e ? e->label : STR_COUNT;
	}
	return settings_page_title(page());
}

/* What a row's right side is, which says what kind of row it is. */
static ui_trailing trailing_of(settings_kind kind)
{
	switch (kind) {
	case SETTINGS_KIND_NAV:
	case SETTINGS_KIND_CHOICE:
		return UI_TRAIL_CHEVRON;
	case SETTINGS_KIND_TOGGLE:
		return UI_TRAIL_SWITCH;
	case SETTINGS_KIND_RADIO:
		return UI_TRAIL_CHECK;
	default:
		return UI_TRAIL_NONE;
	}
}

static void parse_category(int i, const settings_entry *e, ui_rect row)
{
	/* The name leaves room for the chevron on its line; the summary has
	 * the whole line under it. */
	int x = list_text_x(row);
	int chevron = ui_px_ceil(ui_text_width(&chevron_text, TXT_META));
	parse_fitted(&label_text[i], tr(e->label), TXT_CABEZA,
	             row.x + row.w - SP_2 - chevron - SP_2 - x);
	const char *summary = row_value(e);
	has_value[i] = summary && summary[0];
	if (has_value[i])
		parse_fitted(&value_text[i], summary, TXT_CUERPO,
		             row.x + row.w - SP_2 - x);
}

static void parse_row(int i, settings_kind kind, ui_rect row)
{
	const settings_entry *e = entry(i);
	const char *label = e ? tr(e->label)
	                      : settings_choice_label(nav.choice, i);
	parse(&label_text[i], label);
	const char *value = e ? row_value(e) : NULL;
	has_value[i] = value && value[0];
	if (!has_value[i])
		return;
	ui_setting s = { &label_text[i], NULL, &chevron_text, trailing_of(kind),
	                 false };
	parse_fitted(&value_text[i], value, TXT_CUERPO,
	             ui_setting_value_room(row.w, &s));
}

static void ensure_bubble(void)
{
	if (bubble_id == STR_COUNT ||
	    (parsed_bubble == bubble_id && bubble_lang == lang_get()))
		return;
	C2D_TextBufClear(bubble_buf);
	ui_parse(&bubble_text, bubble_buf, tr(bubble_id));
	C2D_TextOptimize(&bubble_text);
	parsed_bubble = bubble_id;
	bubble_lang = lang_get();
}

static void ensure_parsed(void)
{
	if (parsed && parsed_lang == lang_get() && parsed_page == page() &&
	    parsed_choice == nav.choice && parsed_gen == values_gen)
		return;
	C2D_TextBufClear(text_buf);
	parse(&chevron_text, ">");
	ui_rect header = settings_header_rect_at(0);
	parse_fitted(&header_text, tr(page_title()), TXT_TITULO,
	             settings_header_title_w(header));
	settings_layout l = settings_nav_layout(&nav);
	for (int i = 0; i < l.count; i++) {
		ui_rect row = settings_row_rect(&l, i);
		if (l.kind[i] == SETTINGS_KIND_CATEGORY)
			parse_category(i, entry(i), row);
		else
			parse_row(i, l.kind[i], row);
	}
	for (int i = 0; i < GLYPH_COUNT; i++)
		parse(&letter_text[i], glyph_letters[i]);
	for (int i = 0; i < HINT_COUNT; i++)
		parse(&hint_text[i], tr(hint_ids[i]));
	parsed = true;
	parsed_lang = lang_get();
	parsed_page = page();
	parsed_choice = nav.choice;
	parsed_gen = values_gen;
}

/* --- State ------------------------------------------------------------- */

static settings_look current_look(void)
{
	settings_look look;
	memset(&look, 0, sizeof(look));
	look.page = page();
	look.choice = nav.choice;
	look.focus = *focus_ref();
	look.scroll = *scroll_ref();
	look.edge = edge_frames > 0 ? edge_dir * EDGE_SHIFT : 0;
	look.edge_across = look.edge && edge_across;
	for (int i = 0; i < SETTINGS_PAGE_MAX; i++)
		if (press_down(&press_row[i]))
			look.rows |= 1u << i;
	look.header = press_down(&press_header);
	look.bubble = bubble_frames >= 0 ? bubble_id : STR_COUNT;
	for (int i = 0; i < GLYPH_COUNT; i++)
		look.glyph[i] = press_down(&press_glyph[i]);
	look.reading = reading;
	return look;
}

static void tick(void)
{
	for (int i = 0; i < SETTINGS_PAGE_MAX; i++)
		press_tick(&press_row[i]);
	press_tick(&press_header);
	for (int i = 0; i < GLYPH_COUNT; i++)
		press_tick(&press_glyph[i]);
	if (edge_frames > 0)
		edge_frames--;
	int shown = armed_row >= 0 ? CONFIRM_FRAMES : BUBBLE_SHOW;
	if (bubble_frames >= 0 && ++bubble_frames >= shown) {
		bubble_frames = -1;
		armed_row = -1;
	}
}

static void show_bubble(str_id text, int armed)
{
	bubble_id = text;
	bubble_frames = 0;
	armed_row = armed;
}

void view_settings_notice(str_id text)
{
	show_bubble(text, -1);
}

/* --- Input ------------------------------------------------------------- */

static settings_event no_event(void)
{
	settings_event ev = { SETTINGS_EVENT_NONE, SETTINGS_ID_NONE, 0 };
	return ev;
}

static settings_event event(settings_event_kind kind, settings_id id,
                            int value)
{
	settings_event ev = { kind, id, value };
	return ev;
}

static void queue(settings_step step, int row, const press_state *press)
{
	pending = step;
	pending_row = row;
	pending_press = press;
}

/* A or a tap on row `i`, its press already begun. A switch or a choice
 * changes at once; what opens waits for the press to show. */
static settings_event activate(int i)
{
	if (page() == SETTINGS_PAGE_PICKER) {
		/* An option: chosen at once, and back to its choice, which
		 * already shows it, once the press has been seen. */
		queue(STEP_BACK, -1, &press_row[i]);
		return event(SETTINGS_EVENT_SET, nav.choice, i);
	}
	const settings_entry *e = entry(i);
	if (!e)
		return no_event();
	switch (e->kind) {
	case SETTINGS_KIND_TOGGLE:
		return event(SETTINGS_EVENT_SET, e->id, !value_of(e->id));
	case SETTINGS_KIND_ACTION:
		/* One that would stop the music asks for a second A on the
		 * same row while its bubble shows (as removing a download). */
		if (e->confirm != STR_COUNT && value_of(e->id) &&
		    !(armed_row == i && bubble_frames >= 0)) {
			show_bubble(e->confirm, i);
			return no_event();
		}
		armed_row = -1;
		bubble_frames = -1;
		queue(STEP_OPEN, i, &press_row[i]);
		return no_event();
	default:
		queue(STEP_OPEN, i, &press_row[i]);
		return no_event();
	}
}

/* The step that waited for its press. */
static settings_event run_step(settings_step step, int i)
{
	if (step == STEP_BACK) {
		if (nav.depth == 0)
			return event(SETTINGS_EVENT_BACK, SETTINGS_ID_NONE, 0);
		go_up();
		return no_event();
	}
	const settings_entry *e = entry(i);
	if (!e)
		return no_event();
	switch (e->kind) {
	case SETTINGS_KIND_CATEGORY:
	case SETTINGS_KIND_NAV:
		open_page(e->target, 0);
		return no_event();
	case SETTINGS_KIND_CHOICE:
		/* Its options, the focus on the current one. */
		if (settings_nav_open_picker(&nav, e->id, value_of(e->id)))
			page_changed();
		return no_event();
	case SETTINGS_KIND_ACTION:
		return event(SETTINGS_EVENT_RUN, e->id, 0);
	default:
		return no_event();
	}
}

/* The row SELECT presses: the language's on its page, or, on its picker,
 * the option it switches to. -1 when neither shows. */
static int language_row(void)
{
	if (page() == SETTINGS_PAGE_PICKER)
		return nav.choice == SETTINGS_ID_LANGUAGE
		       ? (int)lang_next(lang_get()) : -1;
	return settings_index_of(page(), SETTINGS_ID_LANGUAGE);
}

static void release_keys(u32 up)
{
	if (up & KEY_A) {
		press_end(&press_glyph[GLYPH_A]);
		if (touch.target < 0) {
			for (int i = 0; i < SETTINGS_PAGE_MAX; i++)
				press_end(&press_row[i]);
			press_end(&press_header);
		}
	}
	if (up & KEY_B) {
		press_end(&press_glyph[GLYPH_B]);
		if (touch.target < 0)
			press_end(&press_header);
	}
	if (up & (KEY_LEFT | KEY_RIGHT))
		press_end(&press_glyph[GLYPH_DPAD]);
	if ((up & KEY_SELECT) && touch.target < 0)
		for (int i = 0; i < SETTINGS_PAGE_MAX; i++)
			press_end(&press_row[i]);
}

static press_state *target_press(int target)
{
	return target == TARGET_HEADER ? &press_header : &press_row[target];
}

/* One frame of inertia, up to either end. */
static void coast(const settings_layout *l)
{
	if (!list_fling_active(&fling)) {
		list_fling_rest(&fling);
		return;
	}
	int next = settings_clamp_scroll(l, *scroll_ref() +
	                                    list_fling_step(&fling));
	if (next == *scroll_ref())
		list_fling_stop(&fling);
	else
		*scroll_ref() = next;
}

/* Tapping a row focuses and presses it, lifting acts; tapping the header
 * goes back; dragging scrolls (6.4, 6.9). Returns true while the stylus
 * owns the input; `*ev` is what a tap did. */
static bool handle_touch(u32 down, u32 held, u32 up, settings_event *ev)
{
	settings_layout l = settings_nav_layout(&nav);
	touchPosition pos;
	/* A touch catches a coasting page and does nothing else; a button
	 * stops it. */
	bool caught = (down & KEY_TOUCH) && list_fling_active(&fling);
	if (down & ~(u32)KEY_TOUCH)
		list_fling_stop(&fling);
	if (!((held | up) & KEY_TOUCH))
		coast(&l);
	if (up & KEY_TOUCH) {
		bool was = drag.dragging;
		drag.down = drag.dragging = false;
		if (was) {
			list_fling_release(&fling);
			return true;
		}
	} else if (held & KEY_TOUCH) {
		hidTouchRead(&pos);
		if (!(down & KEY_TOUCH))
			list_fling_track(&fling, pos.py);
		if (down & KEY_TOUCH) {
			list_fling_begin(&fling, pos.py);
			if (pos.py >= settings_view_top() &&
			    pos.py < settings_view_bottom() && !tabbar_touching()) {
				list_drag_begin(&drag, pos.py, *scroll_ref());
				drag_focus = *focus_ref();
			}
		} else if (list_drag_update(&drag, pos.py)) {
			if (touch.target >= 0) {
				press_cancel(target_press(touch.target));
				touch.target = -1;
				*focus_ref() = drag_focus;
			}
			*scroll_ref() = settings_clamp_scroll(&l, drag.start_scroll -
			                                      (pos.py - drag.start_y));
			return true;
		}
	}
	int hit = -1;
	if ((held & KEY_TOUCH) && !caught) {
		hidTouchRead(&pos);
		int at = settings_hit_test(&l, pos.px, pos.py, *scroll_ref());
		if (at == SETTINGS_HIT_BACK)
			hit = TARGET_HEADER;
		else if (settings_focusable(&l, at, disabled_rows()))
			hit = at;
	}
	int control;
	touch_event te = touch_track_update(&touch, (down & KEY_TOUCH) != 0,
	                                    (held & KEY_TOUCH) != 0,
	                                    (up & KEY_TOUCH) != 0, hit, &control);
	switch (te) {
	case TOUCH_PRESS:
		*focus_ref() = control == TARGET_HEADER ? SETTINGS_FOCUS_BACK
		                                        : control;
		press_begin(target_press(control));
		break;
	case TOUCH_CANCEL:
		press_cancel(target_press(control));
		break;
	case TOUCH_ACTIVATE:
		press_end(target_press(control));
		if (control == TARGET_HEADER)
			queue(STEP_BACK, -1, &press_header);
		else
			*ev = activate(control);
		break;
	case TOUCH_NONE:
		break;
	}
	return touch.target >= 0;
}

settings_event view_settings_update(u32 down)
{
	u32 held = hidKeysHeld();
	u32 up = hidKeysUp();
	ensure_parsed();
	ensure_bubble();
	tick();
	release_keys(up);

	if (pending != STEP_NONE) {
		if (!press_shown(pending_press))
			return no_event();
		settings_step step = pending;
		pending = STEP_NONE;
		pending_press = NULL;
		return run_step(step, pending_row);
	}

	settings_event ev = no_event();
	if (handle_touch(down, held, up, &ev) || ev.kind != SETTINGS_EVENT_NONE ||
	    pending != STEP_NONE)
		return ev;

	settings_layout l = settings_nav_layout(&nav);
	int *focus = focus_ref();
	/* 6.2: the focus moves, and shows, in the same frame. */
	if (down & (KEY_UP | KEY_DOWN)) {
		int delta = (down & KEY_UP) ? -1 : 1;
		bool bumped;
		*focus = settings_focus_move(&l, *focus, delta, disabled_rows(),
		                             &bumped);
		if (bumped) {
			edge_frames = ANIM_EDGE;
			edge_dir = delta;
			edge_across = false;
		}
	}
	/* The focus shows whole, also after a drag left it out of view. */
	if (down & (KEY_UP | KEY_DOWN | KEY_A))
		*scroll_ref() = settings_scroll_to(&l, *focus, *scroll_ref());
	/* Left and right step through a choice's options without opening
	 * them: in Settings they do nothing else, the pages are short. */
	const settings_entry *focused = entry(*focus);
	if ((down & (KEY_LEFT | KEY_RIGHT)) && focused &&
	    focused->kind == SETTINGS_KIND_CHOICE) {
		int delta = (down & KEY_LEFT) ? -1 : 1;
		press_begin(&press_glyph[GLYPH_DPAD]);
		bool bumped;
		int next = settings_choice_step(value_of(focused->id), delta,
		                                settings_choice_count(focused->id),
		                                &bumped);
		if (!bumped)
			return event(SETTINGS_EVENT_SET, focused->id, next);
		edge_frames = ANIM_EDGE;
		edge_dir = delta;
		edge_across = true;
		return no_event();
	}
	if ((down & KEY_A) && focus_on_back(&l, *focus)) {
		press_begin(&press_header);
		press_begin(&press_glyph[GLYPH_A]);
		queue(STEP_BACK, -1, &press_header);
		return no_event();
	}
	if ((down & KEY_A) && settings_focusable(&l, *focus, disabled_rows())) {
		press_begin(&press_row[*focus]);
		press_begin(&press_glyph[GLYPH_A]);
		return activate(*focus);
	}
	if (down & KEY_B) {
		press_begin(&press_glyph[GLYPH_B]);
		if (l.header)
			press_begin(&press_header);
		queue(STEP_BACK, -1, &press_glyph[GLYPH_B]);
	} else if (down & KEY_SELECT) {
		/* 6.5: the language row, or its picker's option, shows the
		 * press and the new language; anywhere else, a bubble with
		 * its name. */
		int i = language_row();
		if (i >= 0)
			press_begin(&press_row[i]);
		else
			show_bubble(STR_LANG_NAME, -1);
		return event(SETTINGS_EVENT_LANGUAGE, SETTINGS_ID_LANGUAGE, 0);
	}
	return no_event();
}

bool view_settings_dirty(void)
{
	if (!parsed || parsed_lang != lang_get() || parsed_page != page() ||
	    parsed_choice != nav.choice || parsed_gen != values_gen ||
	    (bubble_frames >= 0 && bubble_lang != lang_get()) || !drawn_valid)
		return true;
	settings_look look = current_look();
	return memcmp(&look, &drawn, sizeof(look)) != 0;
}

/* --- Top screen -------------------------------------------------------- */

void view_settings_top_info(settings_top_info *out)
{
	memset(out, 0, sizeof(*out));
	out->title = page_title();
	out->desc = STR_COUNT;
	settings_layout l = settings_nav_layout(&nav);
	int focus = *focus_ref();
	/* On the back button: where it leads. */
	if (focus_on_back(&l, focus)) {
		snprintf(out->label, sizeof(out->label), "%s", tr(STR_HINT_BACK));
		return;
	}
	if (!settings_focusable(&l, focus, disabled_rows()))
		return;
	if (page() == SETTINGS_PAGE_PICKER) {
		snprintf(out->label, sizeof(out->label), "%s",
		         settings_choice_label(nav.choice, focus));
		out->desc = settings_choice_desc(nav.choice, focus);
		const settings_entry *choice = settings_find(nav.choice, NULL);
		if (out->desc == STR_COUNT && choice)
			out->desc = choice->desc;
		return;
	}
	const settings_entry *e = entry(focus);
	if (!e)
		return;
	snprintf(out->label, sizeof(out->label), "%s", tr(e->label));
	out->desc = e->desc;
	const char *value = NULL;
	if (e->kind == SETTINGS_KIND_TOGGLE)
		value = tr(value_of(e->id) ? STR_SETTINGS_ON : STR_SETTINGS_OFF);
	else if (e->kind == SETTINGS_KIND_CHOICE)
		value = row_value(e);
	if (value)
		snprintf(out->value, sizeof(out->value), "%s", value);
}

/* --- Drawing ----------------------------------------------------------- */

static void draw_row(const settings_layout *l, int i,
                     const settings_look *look)
{
	ui_rect r = settings_row_rect_at(l, i, look->scroll);
	bool focused = i == look->focus;
	if (focused)
		r = look->edge_across ? ui_rect_offset(r, look->edge, 0)
		                      : ui_rect_offset(r, 0, look->edge);
	/* Scrolled rows slide under the bars, drawn after them (the tab bar
	 * by the caller). */
	if (r.y + r.h + PRESS_SHIFT <= settings_view_top() ||
	    r.y >= settings_view_bottom())
		return;
	bool pressed = (look->rows >> i) & 1u;
	const C2D_Text *value = has_value[i] ? &value_text[i] : NULL;
	switch (l->kind[i]) {
	case SETTINGS_KIND_CATEGORY: {
		const settings_entry *e = entry(i);
		ui_category_row(r, focused, pressed, e ? e->icon : 0, &label_text[i],
		                value, &chevron_text);
		break;
	}
	case SETTINGS_KIND_HEADER: {
		/* A section's title (5.3): no surface, resting on the bottom. */
		int cy = r.y + r.h - SP_1 - ui_line_height(TXT_META) / 2;
		ui_text(&label_text[i], r.x + SP_1, cy, TXT_META, COL_TEXTO_2);
		break;
	}
	default: {
		const settings_entry *e = entry(i);
		bool on = l->kind[i] == SETTINGS_KIND_RADIO
		          ? i == value_of(nav.choice)
		          : e && value_of(e->id) != 0;
		ui_setting s = { &label_text[i], value, &chevron_text,
		                 trailing_of(l->kind[i]), on };
		ui_control_look button = {
			.pressed = pressed,
			.focused = focused,
			.disabled = (disabled_rows() >> i) & 1u,
		};
		ui_setting_row(r, button, &s);
		break;
	}
	}
}

/* What A does on the focused row, as the bar says it (5.6). */
static int a_hint(const settings_layout *l, int focus)
{
	if (focus_on_back(l, focus))
		return HINT_BACK;
	if (focus < 0 || focus >= l->count)
		return HINT_CHOOSE;
	switch (l->kind[focus]) {
	case SETTINGS_KIND_CATEGORY:
	case SETTINGS_KIND_NAV:
		return HINT_OPEN;
	case SETTINGS_KIND_TOGGLE: {
		const settings_entry *e = entry(focus);
		return e && value_of(e->id) ? HINT_TURN_OFF : HINT_TURN_ON;
	}
	default:
		return HINT_CHOOSE;
	}
}

/* The bar (5.6): what A does on the focused row, left and right on a
 * choice, and B. */
static void draw_bar(const settings_layout *l, const settings_look *look)
{
	ui_hint hints[GLYPH_COUNT];
	int n = 0;
	hints[n++] = (ui_hint){ &letter_text[GLYPH_A],
	                        &hint_text[a_hint(l, look->focus)],
	                        glyph_colors[GLYPH_A], look->glyph[GLYPH_A], NULL };
	C2D_Image dpad = icon_image(ICON_DPAD_LR);
	const settings_entry *focused = entry(look->focus);
	if (focused && focused->kind == SETTINGS_KIND_CHOICE)
		hints[n++] = (ui_hint){ &letter_text[GLYPH_DPAD],
		                        &hint_text[HINT_CHANGE],
		                        glyph_colors[GLYPH_DPAD],
		                        look->glyph[GLYPH_DPAD], &dpad };
	hints[n++] = (ui_hint){ &letter_text[GLYPH_B], &hint_text[HINT_BACK],
	                        glyph_colors[GLYPH_B], look->glyph[GLYPH_B], NULL };
	ui_button_bar(settings_hints_rect(), hints, n);
}

/* With the release's notes open, as an artist's biography (7.11):
 * [▲▼] Scroll [A] Close [B] Close. */
static void draw_reading_bar(const settings_look *look)
{
	ui_hint hints[GLYPH_COUNT];
	int n = 0;
	C2D_Image updown = icon_image(ICON_DPAD_UD);
	hints[n++] = (ui_hint){ &letter_text[GLYPH_DPAD], &hint_text[HINT_SCROLL],
	                        glyph_colors[GLYPH_DPAD], look->glyph[GLYPH_DPAD],
	                        &updown };
	hints[n++] = (ui_hint){ &letter_text[GLYPH_A], &hint_text[HINT_CLOSE],
	                        glyph_colors[GLYPH_A], look->glyph[GLYPH_A], NULL };
	hints[n++] = (ui_hint){ &letter_text[GLYPH_B], &hint_text[HINT_CLOSE],
	                        glyph_colors[GLYPH_B], look->glyph[GLYPH_B], NULL };
	ui_button_bar(settings_hints_rect(), hints, n);
}

void view_settings_draw_bottom(void)
{
	ensure_parsed();
	settings_look look = current_look();
	settings_layout l = settings_nav_layout(&nav);

	if (l.header) {
		ui_rect h = settings_header_rect_at(look.scroll);
		if (h.y + h.h > settings_view_top())
			ui_page_header(h, look.header,
			               focus_on_back(&l, look.focus), &header_text);
	}
	/* The focused row last: its nudge goes over its neighbours. */
	for (int i = 0; i < l.count; i++)
		if (i != look.focus)
			draw_row(&l, i, &look);
	if (look.focus >= 0 && look.focus < l.count)
		draw_row(&l, look.focus, &look);
	if (settings_max_scroll(&l) > 0) {
		ui_fill(settings_scroll_track(), COL_CAPA);
		ui_fill(settings_scroll_thumb(&l, look.scroll), COL_CLOROFILA);
	}

	if (look.reading)
		draw_reading_bar(&look);
	else
		draw_bar(&l, &look);

	if (look.bubble != STR_COUNT) {
		ensure_bubble();
		C2D_Image icon = icon_image(look.bubble == STR_LANG_NAME
		                            ? ICON_LANGUAGE : ICON_NOTE);
		ui_bubble(list_bubble_rect(ui_bubble_content_width(&bubble_text)),
		          &icon, &bubble_text);
	}

	drawn = look;
	drawn_valid = true;
}
