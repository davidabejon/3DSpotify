#include "view_queue.h"

#include "art_cache.h"
#include "draw.h"
#include "icons.h"
#include "list_logic.h"
#include "marquee_logic.h"
#include "press_logic.h"
#include "queue_logic.h"
#include "theme.h"
#include "track_list.h"
#include "ui_font.h"

#include <citro2d.h>

#include <stdio.h>
#include <string.h>

#define STATIC_GLYPHS 384
/* The header: its two lines and the position. */
#define HEADER_GLYPHS (UI_FIELD_SIZE + 128)
/* "Press X again to remove" stays, and X is waited for, this long (2 s,
 * as in the downloads manager, 7.13). */
#define CONFIRM_FRAMES 120

/* The button bar (STYLES.md 5.6). */
enum { GLYPH_A, GLYPH_B, GLYPH_X, GLYPH_COUNT };
static const char *const glyph_letters[GLYPH_COUNT] = { "A", "B", "X" };
static const u32 glyph_colors[GLYPH_COUNT] = { COL_BTN_A, COL_BTN_B,
                                               COL_BTN_X };

static track_list list;
static queue_info info;
/* The order as the list last saw it: what changed says whether the rows
 * moved or only grew. */
static int seen[TRACK_LIST_MAX];
static int seen_count;
static bool opening = true;
/* The focused row was asked to be removed: the next order lacks it. */
static bool removing;

static C2D_TextBuf static_buf, header_buf;
static C2D_Text letter_text[GLYPH_COUNT];
static C2D_Text hint_play, hint_remove, hint_back, bubble_text, adding_text;
static C2D_Text kicker_text, name_text, place_text;
/* What the header was parsed from. */
static queue_origin origin;
/* The list's name: its width, and when its marquee (5.15) started. */
static int name_w;
static u64 name_ms;
static int place_current = -1, place_count = -1;
static press_state press_back;
static touch_track back_touch = { -1 };
static bool stale = true;
static lang_id parsed_lang = LANG_COUNT;

static press_state press_glyph[GLYPH_COUNT];
static queue_view_action pending = QUEUE_VIEW_NONE;
static const press_state *pending_press;
static int action_track;

/* The bubble (5.9): frames shown, or -1. `armed` is the track a second X
 * removes, -1 when the bubble says something else. */
static int bubble_frames = -1;
static str_id bubble_id = STR_QUEUE_REMOVE_AGAIN;
static bool bubble_ok;
static int armed = -1;

/* The top screen's card, and the track it was built from. */
static detail_doc preview;
static char preview_uri[sizeof(((sp_track *)0)->uri)];
static int preview_still;

typedef struct {
	track_list_look list;
	int count;
	bool glyph[GLYPH_COUNT];
	int bubble;             /* the bubble's text, -1 when none */
	bool back, shuffled, adding;
	queue_repeat repeat;
	int current;
	int roll;               /* the name's marquee; -1 when it fits */
} queue_look;
static queue_look drawn;
static bool drawn_valid;

/* --- Lifetime ---------------------------------------------------------- */

bool view_queue_init(void)
{
	static_buf = C2D_TextBufNew(STATIC_GLYPHS);
	header_buf = C2D_TextBufNew(HEADER_GLYPHS);
	if (!static_buf || !header_buf ||
	    !track_list_init(&list, TRACK_LIST_THUMBS)) {
		view_queue_exit();
		return false;
	}
	list.is_queue = true;
	track_list_set_frame(&list, list_queue_frame());
	return true;
}

void view_queue_exit(void)
{
	C2D_TextBuf *bufs[] = { &static_buf, &header_buf };
	for (size_t i = 0; i < sizeof(bufs) / sizeof(bufs[0]); i++) {
		if (*bufs[i])
			C2D_TextBufDelete(*bufs[i]);
		*bufs[i] = NULL;
	}
	track_list_exit(&list);
}

void view_queue_enter(void)
{
	track_list_reset_input(&list);
	for (int i = 0; i < GLYPH_COUNT; i++)
		press_reset(&press_glyph[i]);
	press_reset(&press_back);
	back_touch.target = -1;
	pending = QUEUE_VIEW_NONE;
	pending_press = NULL;
	bubble_frames = -1;
	armed = -1;
	removing = false;
	stale = true;
	drawn_valid = false;
	/* A rolling name starts from rest again. */
	name_ms = osGetTime();
}

void view_queue_open(void)
{
	opening = true;
	view_queue_enter();
}

/* --- Content ----------------------------------------------------------- */

/* The track of the focused row, as the list last saw it, or -1. */
static int focused_track(void)
{
	return list.selected >= 0 && list.selected < seen_count
	       ? seen[list.selected] : -1;
}

/* The card of the focused row: rebuilt when its track changes, its picture
 * asked once the focus has rested (as view_results_preview). */
static void follow_preview(void)
{
	int track = focused_track();
	const sp_track *t = track >= 0 ? &info.tracks[track] : NULL;
	const char *uri = t ? t->uri : "";
	if (strcmp(uri, preview_uri) != 0 || (t && preview.tracks != t)) {
		snprintf(preview_uri, sizeof(preview_uri), "%s", uri);
		preview_still = 0;
		unsigned serial = preview.serial + 1;
		memset(&preview, 0, sizeof(preview));
		preview.serial = serial;
		preview.listeners = -1;
		if (!t)
			return;
		preview.kind = DETAIL_TRACK;
		preview.state = DETAIL_READY;
		preview.preview = preview.single = true;
		/* As the results' card: a longer URI would name another. */
		size_t uri_len = strlen(t->uri);
		if (uri_len < sizeof(preview.uri))
			memcpy(preview.uri, t->uri, uri_len + 1);
		snprintf(preview.title, sizeof(preview.title), "%s", t->name);
		snprintf(preview.subtitle, sizeof(preview.subtitle), "%s", t->artist);
		snprintf(preview.art_small, sizeof(preview.art_small), "%s",
		         t->art_small);
		/* The row itself, read where it is: nothing copied. */
		preview.tracks = (sp_track *)t;
		preview.count = preview.capacity = 1;
		if (art_cache_has(t->art_large))
			snprintf(preview.art, sizeof(preview.art), "%s", t->art_large);
		return;
	}
	if (t && !preview.art[0] && ++preview_still == PREVIEW_DELAY)
		snprintf(preview.art, sizeof(preview.art), "%s", t->art_large);
}

const detail_doc *view_queue_preview(void)
{
	/* The playing track has no card of its own here: the top screen
	 * shows what plays. */
	return preview_uri[0] && list.selected != info.current ? &preview : NULL;
}

void view_queue_set(const queue_info *next)
{
	info = *next;
	int count = info.count < 0 ? 0
	          : info.count > TRACK_LIST_MAX ? TRACK_LIST_MAX : info.count;
	if (info.origin->kind != origin.kind ||
	    strcmp(info.origin->name, origin.name) != 0) {
		origin = *info.origin;
		name_ms = osGetTime();
		stale = true;
	}
	if (info.current != place_current || count != place_count) {
		place_current = info.current;
		place_count = count;
		stale = true;
	}
	if (opening) {
		opening = false;
		/* Before scrolling: it counts towards how far the list goes. */
		track_list_set_tail(&list, info.adding);
		track_list_set_order(&list, info.order);
		track_list_set(&list, info.tracks, count, info.current);
		track_list_set_current(&list, info.current);
		/* The track playing first, what comes next under it. */
		track_list_scroll_to(&list, info.current);
		preview_uri[0] = '\0';
	} else if (count != seen_count ||
	           memcmp(seen, info.order,
	                  (size_t)count * sizeof(seen[0])) != 0) {
		if (queue_only_grew(seen, seen_count, info.order, count)) {
			track_list_extend(&list, count);
		} else if (removing) {
			/* The tracks are numbered anew, so none is followed; the
			 * rows stay put unless the focus would leave the view. */
			int first = list.first;
			track_list_resync(&list, count,
			                  queue_focus_removed(list.selected));
			track_list_scroll_to(&list, first);
		} else {
			track_list_resync(&list, count,
			                  queue_focus_follow(info.order, count,
			                                     focused_track(),
			                                     list.selected));
		}
	}
	removing = false;
	memcpy(seen, info.order, (size_t)count * sizeof(seen[0]));
	seen_count = count;
	track_list_set_current(&list, info.current);
	/* After the rows: a radio's new ones take the loading row's place
	 * without the list moving. */
	track_list_set_tail(&list, info.adding);
}

/* --- Text -------------------------------------------------------------- */

static void parse(C2D_Text *text, const char *string)
{
	ui_parse(text, static_buf, string);
	C2D_TextOptimize(text);
}

/* Where the header's text starts, right of the back button. */
static int header_text_x(void)
{
	ui_rect back = list_queue_back_rect();
	return back.x + back.w + SP_3;
}

/* The room of the list's name: up to the right margin. */
static int name_box_w(void)
{
	return SCREEN_BOTTOM_W - SP_2 - header_text_x();
}

/* "Queue - Album" over the album's name, and the position. */
static void parse_header(void)
{
	C2D_TextBufClear(header_buf);
	const char *kind = NULL;
	const char *name = origin.name;
	char based[192];
	switch (origin.kind) {
	case ORIGIN_ALBUM:
		kind = tr(STR_QUEUE_ALBUM);
		break;
	case ORIGIN_PLAYLIST:
		kind = tr(STR_PLAYLIST_TYPE);
		break;
	case ORIGIN_LIKED:
		kind = tr(STR_PLAYLIST_TYPE);
		name = tr(STR_LIKED_SONGS);
		break;
	case ORIGIN_ARTIST:
		kind = tr(STR_ARTIST_TOP_TRACKS);
		break;
	case ORIGIN_RADIO:
		kind = tr(STR_QUEUE_RADIO);
		snprintf(based, sizeof(based), tr(STR_QUEUE_BASED_ON_FMT), name);
		name = based;
		break;
	case ORIGIN_DOWNLOADS:
		name = tr(STR_SETTINGS_DOWNLOADS);
		break;
	default:
		name = "";
		break;
	}
	char top[96];
	if (kind)
		snprintf(top, sizeof(top), tr(STR_QUEUE_OF_FMT), kind);
	else
		snprintf(top, sizeof(top), "%s", tr(STR_HINT_QUEUE));
	ui_parse(&kicker_text, header_buf, top);
	C2D_TextOptimize(&kicker_text);
	/* Whole: a name wider than its room rolls instead of being cut. */
	ui_parse(&name_text, header_buf, name[0] ? name : tr(STR_UNTITLED));
	C2D_TextOptimize(&name_text);
	name_w = ui_px_ceil(ui_text_width(&name_text, TXT_CUERPO));
	char place[32];
	snprintf(place, sizeof(place), "%d / %d", place_current + 1,
	         place_count);
	ui_parse(&place_text, header_buf, place);
	C2D_TextOptimize(&place_text);
}

static void ensure_parsed(void)
{
	if (stale || parsed_lang != lang_get()) {
		C2D_TextBufClear(static_buf);
		for (int i = 0; i < GLYPH_COUNT; i++)
			parse(&letter_text[i], glyph_letters[i]);
		parse(&hint_play, tr(STR_HINT_PLAY));
		parse(&hint_remove, tr(STR_HINT_QUEUE_REMOVE));
		parse(&adding_text, tr(STR_QUEUE_ADDING));
		parse(&hint_back, tr(STR_HINT_BACK));
		parse(&bubble_text, tr(bubble_id));
		parse_header();
		parsed_lang = lang_get();
		stale = false;
	}
	track_list_ensure_parsed(&list);
}

static void show_bubble(str_id text, bool ok)
{
	bubble_id = text;
	bubble_ok = ok;
	bubble_frames = 0;
	stale = true;
}

/* --- State ------------------------------------------------------------- */

static queue_look current_look(void)
{
	queue_look look = {
		.list = track_list_get_look(&list),
		.count = list.count,
		.bubble = bubble_frames >= 0 ? (int)bubble_id : -1,
		.back = press_down(&press_back),
		.shuffled = info.shuffled,
		.adding = info.adding,
		.repeat = info.repeat,
		.current = info.current,
		.roll = marquee_roll((unsigned)(osGetTime() - name_ms), name_w,
		                     name_box_w()),
	};
	for (int i = 0; i < GLYPH_COUNT; i++)
		look.glyph[i] = press_down(&press_glyph[i]);
	return look;
}

static bool same_look(const queue_look *a, const queue_look *b)
{
	if (!track_list_same_look(&a->list, &b->list) || a->count != b->count ||
	    a->bubble != b->bubble || a->back != b->back ||
	    a->shuffled != b->shuffled || a->adding != b->adding ||
	    a->repeat != b->repeat || a->current != b->current ||
	    a->roll != b->roll)
		return false;
	for (int i = 0; i < GLYPH_COUNT; i++)
		if (a->glyph[i] != b->glyph[i])
			return false;
	return true;
}

static void tick(void)
{
	track_list_tick(&list);
	press_tick(&press_back);
	for (int i = 0; i < GLYPH_COUNT; i++)
		press_tick(&press_glyph[i]);
	if (bubble_frames >= 0 &&
	    ++bubble_frames >= (armed >= 0 ? CONFIRM_FRAMES : BUBBLE_SHOW)) {
		bubble_frames = -1;
		armed = -1;
	}
}

/* --- Input ------------------------------------------------------------- */

/* The track playing cannot be removed. */
static bool removable(void)
{
	return focused_track() >= 0 && list.selected != info.current;
}

static void queue(queue_view_action action, const press_state *press)
{
	/* The row asked for now, wherever it has moved to when it acts. */
	if (action == QUEUE_VIEW_PLAY)
		action_track = focused_track();
	pending = action;
	pending_press = press;
}

/* The header's back button: true while the stylus is on it. */
static bool handle_back(u32 down, u32 held, u32 up)
{
	int hit = -1;
	if (held & KEY_TOUCH) {
		touchPosition pos;
		hidTouchRead(&pos);
		if (ui_rect_contains(list_queue_back_zone(), pos.px, pos.py))
			hit = 0;
	}
	int control;
	touch_event event = touch_track_update(&back_touch,
	                                       (down & KEY_TOUCH) != 0,
	                                       (held & KEY_TOUCH) != 0,
	                                       (up & KEY_TOUCH) != 0, hit,
	                                       &control);
	if (event == TOUCH_PRESS) {
		press_begin(&press_back);
	} else if (event == TOUCH_CANCEL) {
		press_cancel(&press_back);
	} else if (event == TOUCH_ACTIVATE) {
		press_end(&press_back);
		queue(QUEUE_VIEW_BACK, &press_back);
	}
	return back_touch.target >= 0 || event != TOUCH_NONE;
}

static queue_view_action handle_input(u32 down)
{
	u32 held = hidKeysHeld();
	u32 up = hidKeysUp();
	ensure_parsed();
	tick();
	if (up & KEY_A) {
		press_end(&press_glyph[GLYPH_A]);
		track_list_release(&list);
	}
	if (up & KEY_B) {
		press_end(&press_glyph[GLYPH_B]);
		if (back_touch.target < 0)
			press_end(&press_back);
	}
	if (up & KEY_X)
		press_end(&press_glyph[GLYPH_X]);
	/* Uploads happen here, on the main thread, never while drawing. */
	track_list_thumbs_frame(&list);

	if (pending != QUEUE_VIEW_NONE) {
		if (!press_shown(pending_press))
			return QUEUE_VIEW_NONE;
		queue_view_action action = pending;
		pending = QUEUE_VIEW_NONE;
		pending_press = NULL;
		return action;
	}

	if (handle_back(down, held, up) || pending != QUEUE_VIEW_NONE)
		return QUEUE_VIEW_NONE;
	track_list_touch touched = track_list_update_touch(&list, down, held, up);
	if (touched == TRACK_LIST_ACTIVATE)
		queue(QUEUE_VIEW_PLAY, &list.press);
	if (touched != TRACK_LIST_IDLE)
		return QUEUE_VIEW_NONE;

	if (track_list_realign(&list, down, KEY_A | KEY_X)) {
		/* 6.6: the first press only brings the focus back into view. */
		if (down & KEY_A)
			press_begin(&press_glyph[GLYPH_A]);
		if (down & KEY_X)
			press_begin(&press_glyph[GLYPH_X]);
		return QUEUE_VIEW_NONE;
	}
	track_list_navigate(&list, down);

	if ((down & KEY_A) && focused_track() >= 0) {
		press_begin(&press_glyph[GLYPH_A]);
		queue(QUEUE_VIEW_PLAY, track_list_focused_press(&list));
	} else if ((down & KEY_X) && removable()) {
		press_begin(&press_glyph[GLYPH_X]);
		int track = focused_track();
		if (bubble_frames >= 0 && armed == track) {
			bubble_frames = -1;
			armed = -1;
			action_track = track;
			removing = true;
			return QUEUE_VIEW_REMOVE;
		}
		armed = track;
		show_bubble(STR_QUEUE_REMOVE_AGAIN, false);
	} else if (down & KEY_B) {
		press_begin(&press_glyph[GLYPH_B]);
		press_begin(&press_back);
		queue(QUEUE_VIEW_BACK, &press_glyph[GLYPH_B]);
	} else if (down & KEY_SELECT) {
		armed = -1;
		show_bubble(STR_LANG_NAME, true);
		return QUEUE_VIEW_LANGUAGE;
	}
	return QUEUE_VIEW_NONE;
}

queue_view_action view_queue_update(u32 down)
{
	queue_view_action action = handle_input(down);
	/* After the input: the card follows the focus in the same frame. */
	follow_preview();
	return action;
}

void view_queue_notice(str_id text, bool ok)
{
	armed = -1;
	show_bubble(text, ok);
}

int view_queue_track(void)
{
	return action_track;
}

bool view_queue_dirty(void)
{
	if (stale || parsed_lang != lang_get() || !drawn_valid ||
	    track_list_text_stale(&list))
		return true;
	queue_look look = current_look();
	return !same_look(&look, &drawn);
}

/* --- Drawing ----------------------------------------------------------- */

/* The row after the last one while a radio's tracks are on their way. */
static void draw_adding(const queue_look *look)
{
	ui_rect row = list_row_at_in(list.frame, list.count, look->list.scroll);
	int cy = row.y + row.h / 2;
	C2D_Image icon = icon_image(ICON_QUEUED);
	ui_icon(&icon, row.x + SP_1 + (THUMB_SIZE - ICON_S) / 2, cy - ICON_S / 2,
	        COL_TEXTO_2);
	ui_text(&adding_text, list_text_x(row), cy, TXT_CUERPO, COL_TEXTO_2);
}

/* The panel under the tab bar, over the rows that scroll beneath it: the
 * back button, what is queued, the marks and the position. */
static void draw_header(const queue_look *look)
{
	ui_rect r = list_queue_header_rect();
	ui_fill(r, COL_CAPA);
	ui_fill((ui_rect){ r.x, r.y + r.h - OUTLINE_W, r.w, OUTLINE_W },
	        COL_TINTA);
	ui_control_look button = { .pressed = look->back };
	C2D_Image back = icon_image(ICON_BACK);
	ui_icon_button(list_queue_back_rect(), UI_BUTTON_SECONDARY, button, &back);
	int x = header_text_x();
	int top_cy = r.y + SP_1 + ui_line_height(TXT_META) / 2;
	ui_text(&kicker_text, x, top_cy, TXT_META, COL_TEXTO_2);
	int name_cy = r.y + r.h - SP_1 - ui_line_height(TXT_CUERPO) / 2;
	if (look->roll < 0)
		ui_text(&name_text, x, name_cy, TXT_CUERPO, COL_TEXTO);
	else
		ui_text_marquee(&name_text, x, name_cy, TXT_CUERPO, COL_TEXTO,
		                name_box_w(), look->roll, SCREEN_BOTTOM_W);
	int right = SCREEN_BOTTOM_W - SP_2 -
	            ui_px_ceil(ui_text_width(&place_text, TXT_META));
	ui_text(&place_text, right, top_cy, TXT_META, COL_TEXTO_2);
	if (look->repeat != QUEUE_REPEAT_OFF) {
		right -= ICON_S + SP_1;
		C2D_Image icon = icon_image(look->repeat == QUEUE_REPEAT_TRACK
		                            ? ICON_REPEAT_ONE : ICON_REPEAT);
		ui_icon(&icon, right, top_cy - ICON_S / 2, COL_TEXTO_2);
	}
	if (look->shuffled) {
		right -= ICON_S + SP_1;
		C2D_Image icon = icon_image(ICON_SHUFFLE);
		ui_icon(&icon, right, top_cy - ICON_S / 2, COL_TEXTO_2);
	}
}

void view_queue_draw_bottom(void)
{
	ensure_parsed();
	queue_look look = current_look();

	track_list_draw(&list, &look.list);
	if (look.adding)
		draw_adding(&look);
	draw_header(&look);

	ui_hint hints[GLYPH_COUNT];
	int n = 0;
	hints[n++] = (ui_hint){ &letter_text[GLYPH_A], &hint_play,
	                        glyph_colors[GLYPH_A], look.glyph[GLYPH_A], NULL };
	if (removable())
		hints[n++] = (ui_hint){ &letter_text[GLYPH_X], &hint_remove,
		                        glyph_colors[GLYPH_X], look.glyph[GLYPH_X],
		                        NULL };
	hints[n++] = (ui_hint){ &letter_text[GLYPH_B], &hint_back,
	                        glyph_colors[GLYPH_B], look.glyph[GLYPH_B], NULL };
	/* After the rows: nudged and dragged ones slide under it. */
	ui_button_bar(list_hints_rect(), hints, n);

	if (look.bubble >= 0) {
		C2D_Image icon = icon_image(!bubble_ok ? (armed >= 0 ? ICON_DELETE
		                                                      : ICON_ERROR)
		                            : bubble_id == STR_LANG_NAME
		                                  ? ICON_LANGUAGE : ICON_NOTE);
		ui_bubble(list_bubble_rect(ui_bubble_content_width(&bubble_text)),
		          &icon, &bubble_text);
	}

	drawn = look;
	drawn_valid = true;
}
