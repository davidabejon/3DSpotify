#include "view_settings.h"

#include "draw.h"
#include "icons.h"
#include "lang.h"
#include "list_logic.h"
#include "press_logic.h"
#include "settings_logic.h"
#include "tabbar.h"
#include "theme.h"
#include "ui_font.h"

#include <citro2d.h>

#include <stdio.h>

#define TEXT_GLYPHS 256

/* The button bar (STYLES.md 5.6). */
enum { GLYPH_A, GLYPH_B, GLYPH_COUNT };
static const char *const glyph_letters[GLYPH_COUNT] = { "A", "B" };
static const u32 glyph_colors[GLYPH_COUNT] = { COL_BTN_A, COL_BTN_B };
static const str_id glyph_labels[GLYPH_COUNT] = {
	STR_HINT_CHOOSE, STR_HINT_BACK
};

static C2D_TextBuf text_buf;
static C2D_Text item_text[SETTINGS_ITEM_COUNT];
static C2D_Text letter_text[GLYPH_COUNT];
static C2D_Text hint_text[GLYPH_COUNT];
static lang_id parsed_lang = LANG_COUNT;
static int waiting, parsed_waiting = -1;
static bool autosync;
static int parsed_autosync = -1;
static int mono, parsed_mono = -1;

static settings_item focus = SETTINGS_ITEM_LANGUAGE;
/* The buttons scroll between the bars (settings_logic.h). */
static int scroll;
static list_drag drag;
/* The focus as the stylus came down: a press focuses its button, but a
 * drag is no choice and leaves it where it was. */
static settings_item drag_focus;
static press_state press_item[SETTINGS_ITEM_COUNT];
static press_state press_glyph[GLYPH_COUNT];
static touch_track touch = { -1 };
static settings_action pending = SETTINGS_ACTION_NONE;
static const press_state *pending_press;

typedef struct {
	settings_item focus;
	int scroll;
	bool item[SETTINGS_ITEM_COUNT];
	bool glyph[GLYPH_COUNT];
} settings_look;
static settings_look drawn;
static bool drawn_valid;

bool view_settings_init(void)
{
	text_buf = C2D_TextBufNew(TEXT_GLYPHS);
	return text_buf != NULL;
}

void view_settings_exit(void)
{
	if (text_buf)
		C2D_TextBufDelete(text_buf);
	text_buf = NULL;
}

void view_settings_enter(void)
{
	for (int i = 0; i < SETTINGS_ITEM_COUNT; i++)
		press_reset(&press_item[i]);
	for (int i = 0; i < GLYPH_COUNT; i++)
		press_reset(&press_glyph[i]);
	touch.target = -1;
	drag.down = drag.dragging = false;
	scroll = settings_scroll_to(focus, scroll);
	pending = SETTINGS_ACTION_NONE;
	pending_press = NULL;
	drawn_valid = false;
}

/* --- Text ------------------------------------------------------------- */

static void parse(C2D_Text *text, const char *string)
{
	ui_parse(text, text_buf, string);
	C2D_TextOptimize(text);
}

static void ensure_parsed(void)
{
	if (parsed_lang == lang_get() && parsed_waiting == waiting &&
	    parsed_autosync == (int)autosync &&
	    parsed_mono == mono)
		return;
	C2D_TextBufClear(text_buf);
	char language[64];
	snprintf(language, sizeof(language), tr(STR_SETTINGS_LANGUAGE_FMT),
	         tr(STR_LANG_NAME));
	parse(&item_text[SETTINGS_ITEM_LANGUAGE], language);
	parse(&item_text[SETTINGS_ITEM_SOUND],
	      tr(mono ? STR_SETTINGS_SOUND_MONO : STR_SETTINGS_SOUND_STEREO));
	parsed_mono = mono;
	char downloads[64];
	if (waiting > 0)
		snprintf(downloads, sizeof(downloads),
		         tr(STR_SETTINGS_DOWNLOADS_FMT), waiting);
	else
		snprintf(downloads, sizeof(downloads), "%s",
		         tr(STR_SETTINGS_DOWNLOADS));
	parse(&item_text[SETTINGS_ITEM_DOWNLOADS], downloads);
	parsed_waiting = waiting;
	char sync[64];
	snprintf(sync, sizeof(sync), tr(STR_SETTINGS_AUTOSYNC_FMT),
	         tr(autosync ? STR_SETTINGS_ON : STR_SETTINGS_OFF));
	parse(&item_text[SETTINGS_ITEM_AUTOSYNC], sync);
	parsed_autosync = (int)autosync;
	parse(&item_text[SETTINGS_ITEM_RECONNECT], tr(STR_SETTINGS_RECONNECT));
	parse(&item_text[SETTINGS_ITEM_PAIR], tr(STR_SETTINGS_PAIR));
	for (int i = 0; i < GLYPH_COUNT; i++) {
		parse(&letter_text[i], glyph_letters[i]);
		parse(&hint_text[i], tr(glyph_labels[i]));
	}
	parsed_lang = lang_get();
}

/* --- State ------------------------------------------------------------ */

static settings_look current_look(void)
{
	settings_look look = { .focus = focus, .scroll = scroll };
	for (int i = 0; i < SETTINGS_ITEM_COUNT; i++)
		look.item[i] = press_down(&press_item[i]);
	for (int i = 0; i < GLYPH_COUNT; i++)
		look.glyph[i] = press_down(&press_glyph[i]);
	return look;
}

static bool same_look(const settings_look *a, const settings_look *b)
{
	if (a->focus != b->focus || a->scroll != b->scroll)
		return false;
	for (int i = 0; i < SETTINGS_ITEM_COUNT; i++)
		if (a->item[i] != b->item[i])
			return false;
	for (int i = 0; i < GLYPH_COUNT; i++)
		if (a->glyph[i] != b->glyph[i])
			return false;
	return true;
}

static void tick(void)
{
	for (int i = 0; i < SETTINGS_ITEM_COUNT; i++)
		press_tick(&press_item[i]);
	for (int i = 0; i < GLYPH_COUNT; i++)
		press_tick(&press_glyph[i]);
}

/* --- Input ------------------------------------------------------------ */

static settings_action item_action(settings_item item)
{
	switch (item) {
	case SETTINGS_ITEM_SOUND:
		return SETTINGS_ACTION_SOUND;
	case SETTINGS_ITEM_DOWNLOADS:
		return SETTINGS_ACTION_DOWNLOADS;
	case SETTINGS_ITEM_AUTOSYNC:
		return SETTINGS_ACTION_AUTOSYNC;
	case SETTINGS_ITEM_RECONNECT:
		return SETTINGS_ACTION_RECONNECT;
	case SETTINGS_ITEM_PAIR:
		return SETTINGS_ACTION_PAIR;
	default:
		return SETTINGS_ACTION_LANGUAGE;
	}
}

static void queue(settings_action action, const press_state *press)
{
	pending = action;
	pending_press = press;
}

static void release_keys(u32 up)
{
	if (up & KEY_A) {
		press_end(&press_glyph[GLYPH_A]);
		if (touch.target < 0)
			for (int i = 0; i < SETTINGS_ITEM_COUNT; i++)
				press_end(&press_item[i]);
	}
	if (up & KEY_B)
		press_end(&press_glyph[GLYPH_B]);
	if (up & KEY_SELECT)
		press_end(&press_item[SETTINGS_ITEM_LANGUAGE]);
}

/* Tapping a button focuses and presses it, lifting acts; dragging
 * scrolls (6.4, 6.9). Returns true while the stylus owns the input. */
static bool handle_touch(u32 down, u32 held, u32 up)
{
	touchPosition pos;
	if (up & KEY_TOUCH) {
		bool was = drag.dragging;
		drag.down = drag.dragging = false;
		if (was)
			return true;
	} else if (held & KEY_TOUCH) {
		hidTouchRead(&pos);
		if (down & KEY_TOUCH) {
			if (pos.py >= settings_view_top() &&
			    pos.py < settings_view_bottom() && !tabbar_touching()) {
				list_drag_begin(&drag, pos.py, scroll);
				drag_focus = focus;
			}
		} else if (list_drag_update(&drag, pos.py)) {
			if (touch.target >= 0) {
				press_cancel(&press_item[touch.target]);
				touch.target = -1;
				focus = drag_focus;
			}
			scroll = settings_clamp_scroll(drag.start_scroll -
			                               (pos.py - drag.start_y));
			return true;
		}
	}
	int hit = -1;
	if (held & KEY_TOUCH) {
		hidTouchRead(&pos);
		hit = settings_hit_test(pos.px, pos.py, scroll);
	}
	int control;
	touch_event event = touch_track_update(&touch, (down & KEY_TOUCH) != 0,
	                                       (held & KEY_TOUCH) != 0,
	                                       (up & KEY_TOUCH) != 0, hit,
	                                       &control);
	switch (event) {
	case TOUCH_PRESS:
		focus = (settings_item)control;
		press_begin(&press_item[control]);
		break;
	case TOUCH_CANCEL:
		press_cancel(&press_item[control]);
		break;
	case TOUCH_ACTIVATE:
		press_end(&press_item[control]);
		queue(item_action((settings_item)control), &press_item[control]);
		break;
	case TOUCH_NONE:
		break;
	}
	return touch.target >= 0;
}

settings_action view_settings_update(u32 down)
{
	u32 held = hidKeysHeld();
	u32 up = hidKeysUp();
	ensure_parsed();
	tick();
	release_keys(up);

	if (pending != SETTINGS_ACTION_NONE) {
		/* The language and the switches change at once; leaving waits
		 * for the press. */
		if (pending != SETTINGS_ACTION_LANGUAGE &&
		    pending != SETTINGS_ACTION_AUTOSYNC &&
		    pending != SETTINGS_ACTION_SOUND &&
		    !press_shown(pending_press))
			return SETTINGS_ACTION_NONE;
		settings_action action = pending;
		pending = SETTINGS_ACTION_NONE;
		pending_press = NULL;
		return action;
	}

	if (handle_touch(down, held, up) || pending != SETTINGS_ACTION_NONE)
		return SETTINGS_ACTION_NONE;

	/* 6.2: the focus moves, and shows, in the same frame. */
	if (down & (KEY_UP | KEY_DOWN))
		focus = settings_focus_move(focus, (down & KEY_UP) ? -1 : 1);
	/* The focus shows whole, also after a drag left it out of view. */
	if (down & (KEY_UP | KEY_DOWN | KEY_A))
		scroll = settings_scroll_to(focus, scroll);
	if (down & KEY_A) {
		press_begin(&press_item[focus]);
		press_begin(&press_glyph[GLYPH_A]);
		queue(item_action(focus), &press_item[focus]);
	} else if (down & KEY_B) {
		press_begin(&press_glyph[GLYPH_B]);
		queue(SETTINGS_ACTION_BACK, &press_glyph[GLYPH_B]);
	} else if (down & KEY_SELECT) {
		/* 6.5: the control on screen shows the press. */
		press_begin(&press_item[SETTINGS_ITEM_LANGUAGE]);
		return SETTINGS_ACTION_LANGUAGE;
	}
	return SETTINGS_ACTION_NONE;
}

void view_settings_focus(int item)
{
	if (item >= 0 && item < SETTINGS_ITEM_COUNT)
		focus = (settings_item)item;
	scroll = settings_scroll_to(focus, scroll);
}

void view_settings_set_waiting(int n)
{
	waiting = n < 0 ? 0 : n;
}

void view_settings_set_autosync(bool on)
{
	autosync = on;
}

void view_settings_set_mono(bool on)
{
	mono = on ? 1 : 0;
}

bool view_settings_dirty(void)
{
	if (parsed_lang != lang_get() || parsed_waiting != waiting ||
	    parsed_autosync != (int)autosync ||
	    parsed_mono != mono || !drawn_valid)
		return true;
	settings_look look = current_look();
	return !same_look(&look, &drawn);
}

/* --- Drawing ---------------------------------------------------------- */

void view_settings_draw_bottom(void)
{
	ensure_parsed();
	settings_look look = current_look();

	C2D_Image globe = icon_image(ICON_LANGUAGE);
	C2D_Image download = icon_image(ICON_DOWNLOAD);
	C2D_Image sync = icon_image(ICON_SYNC);
	/* Scrolled buttons slide under the bars, drawn after them (the tab
	 * bar by the caller). */
	for (int i = 0; i < SETTINGS_ITEM_COUNT; i++) {
		ui_rect r = settings_item_rect_at(i, look.scroll);
		if (r.y + r.h + SHADOW_OFF + PRESS_SHIFT <= settings_view_top() ||
		    r.y - FOCUS_GAP - FOCUS_W >= settings_view_bottom())
			continue;
		ui_control_look button = {
			.pressed = look.item[i],
			.focused = focus == (settings_item)i,
		};
		ui_button(r, UI_BUTTON_SECONDARY, button, &item_text[i],
		          i == SETTINGS_ITEM_LANGUAGE ? &globe
		          : i == SETTINGS_ITEM_DOWNLOADS ? &download
		          : i == SETTINGS_ITEM_AUTOSYNC ? &sync : NULL);
	}
	if (settings_max_scroll() > 0) {
		ui_fill(settings_scroll_track(), COL_CAPA);
		ui_fill(settings_scroll_thumb(look.scroll), COL_CLOROFILA);
	}

	ui_hint hints[GLYPH_COUNT];
	for (int i = 0; i < GLYPH_COUNT; i++)
		hints[i] = (ui_hint){ &letter_text[i], &hint_text[i],
		                      glyph_colors[i], look.glyph[i], NULL };
	ui_button_bar(settings_hints_rect(), hints, GLYPH_COUNT);

	drawn = look;
	drawn_valid = true;
}
