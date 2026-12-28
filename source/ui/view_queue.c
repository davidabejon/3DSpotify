#include "view_queue.h"

#include "art_cache.h"
#include "draw.h"
#include "icons.h"
#include "list_logic.h"
#include "press_logic.h"
#include "queue_logic.h"
#include "theme.h"
#include "track_list.h"
#include "ui_font.h"

#include <citro2d.h>

#include <stdio.h>
#include <string.h>

#define STATIC_GLYPHS 256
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

static C2D_TextBuf static_buf;
static C2D_Text letter_text[GLYPH_COUNT];
static C2D_Text hint_play, hint_remove, hint_back, bubble_text;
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
} queue_look;
static queue_look drawn;
static bool drawn_valid;

/* --- Lifetime ---------------------------------------------------------- */

bool view_queue_init(void)
{
	static_buf = C2D_TextBufNew(STATIC_GLYPHS);
	if (!static_buf || !track_list_init(&list, TRACK_LIST_THUMBS)) {
		view_queue_exit();
		return false;
	}
	return true;
}

void view_queue_exit(void)
{
	if (static_buf)
		C2D_TextBufDelete(static_buf);
	static_buf = NULL;
	track_list_exit(&list);
}

void view_queue_enter(void)
{
	track_list_reset_input(&list);
	for (int i = 0; i < GLYPH_COUNT; i++)
		press_reset(&press_glyph[i]);
	pending = QUEUE_VIEW_NONE;
	pending_press = NULL;
	bubble_frames = -1;
	armed = -1;
	stale = true;
	drawn_valid = false;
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
	return preview_uri[0] ? &preview : NULL;
}

void view_queue_set(const queue_info *next)
{
	info = *next;
	int count = info.count < 0 ? 0
	          : info.count > TRACK_LIST_MAX ? TRACK_LIST_MAX : info.count;
	if (opening) {
		opening = false;
		track_list_set_order(&list, info.order);
		track_list_set(&list, info.tracks, count, info.current);
		/* The track playing first, what comes next under it. */
		track_list_scroll_to(&list, info.current);
		preview_uri[0] = '\0';
	} else if (count != seen_count ||
	           memcmp(seen, info.order,
	                  (size_t)count * sizeof(seen[0])) != 0) {
		if (queue_only_grew(seen, seen_count, info.order, count))
			track_list_extend(&list, count);
		else
			track_list_resync(&list, count,
			                  queue_focus_follow(info.order, count,
			                                     focused_track(),
			                                     list.selected));
	}
	memcpy(seen, info.order, (size_t)count * sizeof(seen[0]));
	seen_count = count;
	list.current = info.current;
}

/* --- Text -------------------------------------------------------------- */

static void parse(C2D_Text *text, const char *string)
{
	ui_parse(text, static_buf, string);
	C2D_TextOptimize(text);
}

static void ensure_parsed(void)
{
	if (stale || parsed_lang != lang_get()) {
		C2D_TextBufClear(static_buf);
		for (int i = 0; i < GLYPH_COUNT; i++)
			parse(&letter_text[i], glyph_letters[i]);
		parse(&hint_play, tr(STR_HINT_PLAY));
		parse(&hint_remove, tr(STR_HINT_REMOVE));
		parse(&hint_back, tr(STR_HINT_BACK));
		parse(&bubble_text, tr(bubble_id));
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
	};
	for (int i = 0; i < GLYPH_COUNT; i++)
		look.glyph[i] = press_down(&press_glyph[i]);
	return look;
}

static bool same_look(const queue_look *a, const queue_look *b)
{
	if (!track_list_same_look(&a->list, &b->list) || a->count != b->count ||
	    a->bubble != b->bubble)
		return false;
	for (int i = 0; i < GLYPH_COUNT; i++)
		if (a->glyph[i] != b->glyph[i])
			return false;
	return true;
}

static void tick(void)
{
	track_list_tick(&list);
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

queue_view_action view_queue_update(u32 down)
{
	u32 held = hidKeysHeld();
	u32 up = hidKeysUp();
	ensure_parsed();
	tick();
	if (up & KEY_A) {
		press_end(&press_glyph[GLYPH_A]);
		track_list_release(&list);
	}
	if (up & KEY_B)
		press_end(&press_glyph[GLYPH_B]);
	if (up & KEY_X)
		press_end(&press_glyph[GLYPH_X]);
	/* Uploads happen here, on the main thread, never while drawing. */
	track_list_thumbs_frame(&list);
	follow_preview();

	if (pending != QUEUE_VIEW_NONE) {
		if (!press_shown(pending_press))
			return QUEUE_VIEW_NONE;
		queue_view_action action = pending;
		pending = QUEUE_VIEW_NONE;
		pending_press = NULL;
		return action;
	}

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
			return QUEUE_VIEW_REMOVE;
		}
		armed = track;
		show_bubble(STR_QUEUE_REMOVE_AGAIN, false);
	} else if (down & KEY_B) {
		press_begin(&press_glyph[GLYPH_B]);
		queue(QUEUE_VIEW_BACK, &press_glyph[GLYPH_B]);
	} else if (down & KEY_SELECT) {
		armed = -1;
		show_bubble(STR_LANG_NAME, true);
		return QUEUE_VIEW_LANGUAGE;
	}
	return QUEUE_VIEW_NONE;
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

void view_queue_draw_bottom(void)
{
	ensure_parsed();
	queue_look look = current_look();

	track_list_draw(&list, &look.list);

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
