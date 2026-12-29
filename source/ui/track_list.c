#include "track_list.h"

#include "artist_logic.h"
#include "draw.h"
#include "icons.h"
#include "tabbar.h"
#include "thumbs.h"
#include "theme.h"
#include "ui_font.h"

#include <stdio.h>
#include <string.h>

/* One row's title, artist, duration and number. */
#define ROW_GLYPHS     176
/* Rows off screen laid out per frame after the window moves. */
#define PARSE_AHEAD    2
#define SCRATCH_GLYPHS UI_FIELD_SIZE

static char playing_uri[SP_URI_MAX];

void track_list_set_playing(const char *uri)
{
	snprintf(playing_uri, sizeof(playing_uri), "%s", uri);
}

void track_list_thumbs_frame(track_list *l)
{
	if (l->style == TRACK_LIST_THUMBS)
		thumbs_client_frame(&l->thumbs);
}

void track_list_offer_thumbs(track_list *l)
{
	if (l->style == TRACK_LIST_THUMBS)
		thumbs_client_offer(&l->thumbs);
}

void track_list_allow_thumbs(bool allow)
{
	thumbs_allow(allow);
}

/* --- Lifetime ---------------------------------------------------------- */

bool track_list_init(track_list *l, track_list_style style)
{
	memset(l, 0, sizeof(*l));
	l->style = style;
	l->frame = list_frame_full();
	l->parsed_lang = LANG_COUNT;
	l->stale = true;
	l->press_index = -1;
	l->touch.target = -1;
	l->current = -1;
	bool ok = true;
	for (int i = 0; i < TRACK_LIST_WINDOW; i++) {
		l->buf[i] = C2D_TextBufNew(ROW_GLYPHS);
		ok = ok && l->buf[i];
	}
	l->scratch = C2D_TextBufNew(SCRATCH_GLYPHS);
	if (!ok || !l->scratch) {
		track_list_exit(l);
		return false;
	}
	return true;
}

void track_list_exit(track_list *l)
{
	thumbs_client_release(&l->thumbs);
	for (int i = 0; i < TRACK_LIST_WINDOW; i++) {
		if (l->buf[i])
			C2D_TextBufDelete(l->buf[i]);
		l->buf[i] = NULL;
	}
	if (l->scratch)
		C2D_TextBufDelete(l->scratch);
	l->scratch = NULL;
}

void track_list_reset_input(track_list *l)
{
	press_reset(&l->press);
	l->press_index = -1;
	l->touch.target = -1;
	l->drag.down = l->drag.dragging = false;
	list_fling_stop(&l->fling);
	l->edge_frames = 0;
}

void track_list_cancel_touch(track_list *l)
{
	press_cancel(&l->press);
	l->press_index = -1;
	l->touch.target = -1;
	l->drag.down = l->drag.dragging = false;
	list_fling_stop(&l->fling);
}

static const sp_track *track_at(const track_list *l, int index)
{
	return &l->tracks[l->order ? l->order[index] : index];
}

/* Hands thumbs.c the covers of the window. Keeping ownership, so the
 * rows on screen keep theirs while the window moves. */
static void offer_window(track_list *l, bool replace)
{
	const char *urls[TRACK_LIST_WINDOW];
	int n = l->count - l->base;
	if (n > TRACK_LIST_WINDOW)
		n = TRACK_LIST_WINDOW;
	if (n < 0)
		n = 0;
	for (int i = 0; i < n; i++)
		urls[i] = track_at(l, l->base + i)->art_small;
	if (replace)
		thumbs_client_replace(&l->thumbs, urls, n);
	else
		thumbs_client_set(&l->thumbs, urls, n);
}

/* The first row on screen: `first` counts the frame's lead. */
static int first_row(const track_list *l)
{
	return list_first_row_in(l->frame, l->first);
}

/* The window follows the rows on screen; the fetch priority follows the
 * scroll. */
static void follow_window(track_list *l)
{
	int base = list_window_base(l->base, first_row(l), l->count,
	                            TRACK_LIST_WINDOW);
	if (base != l->base) {
		l->base = base;
		l->moved = true;
		if (l->style == TRACK_LIST_THUMBS)
			offer_window(l, true);
	}
	if (l->style == TRACK_LIST_THUMBS)
		thumbs_client_window(&l->thumbs, first_row(l) - l->base);
}

void track_list_set(track_list *l, const sp_track *tracks, int count,
                    int selected)
{
	if (!tracks)
		count = 0;
	l->tracks = tracks;
	l->count = count < 0 ? 0 : count > TRACK_LIST_MAX ? TRACK_LIST_MAX
	                                                  : count;
	l->selected = list_clamp(selected, l->count);
	l->first = list_align_in(l->frame, 0, l->selected, l->count);
	l->scroll = l->first * LIST_PITCH;
	l->base = list_window_base(0, first_row(l), l->count, TRACK_LIST_WINDOW);
	/* New tracks: thumbs.c is handed their covers by the next claim. */
	offer_window(l, false);
	thumbs_client_window(&l->thumbs, first_row(l) - l->base);
	l->rows = NULL;
	l->stale = true;
	track_list_reset_input(l);
}

void track_list_set_order(track_list *l, const int *order)
{
	l->order = order;
}

void track_list_resync(track_list *l, int count, int selected)
{
	l->count = count < 0 ? 0 : count > TRACK_LIST_MAX ? TRACK_LIST_MAX
	                                                  : count;
	selected = list_clamp(selected, l->count);
	int shift = (selected - l->selected) * LIST_PITCH;
	l->selected = selected;
	int max = list_max_scroll_in(l->frame, l->count);
	l->scroll += shift;
	l->scroll = l->scroll < 0 ? 0 : l->scroll > max ? max : l->scroll;
	l->drag.start_scroll += shift;
	l->first = l->scroll / LIST_PITCH;
	l->base = list_window_base(l->base, first_row(l), l->count,
	                           TRACK_LIST_WINDOW);
	/* The row under a press may be another one now. */
	press_cancel(&l->press);
	l->press_index = -1;
	l->touch.target = -1;
	l->stale = true;
	if (l->style == TRACK_LIST_THUMBS) {
		offer_window(l, true);
		thumbs_client_window(&l->thumbs, first_row(l) - l->base);
	}
}

void track_list_set_current(track_list *l, int current)
{
	if (current == l->current)
		return;
	/* The row that was playing and the one that is say other things. */
	int rows[2] = { l->current, current };
	for (int i = 0; i < 2; i++)
		if (rows[i] >= 0 &&
		    l->slot_row[rows[i] % TRACK_LIST_WINDOW] == rows[i])
			l->slot_row[rows[i] % TRACK_LIST_WINDOW] = -1;
	l->current = current;
	l->moved = true;
}

void track_list_set_tail(track_list *l, bool tail)
{
	l->frame.tail = tail ? 1 : 0;
	int max = list_max_scroll_in(l->frame, l->count);
	if (l->scroll > max) {
		l->scroll = max;
		l->first = l->scroll / LIST_PITCH;
	}
}

void track_list_set_button_active(track_list *l, bool on)
{
	l->button_active = on;
}

void track_list_set_rows(track_list *l, const track_row *rows)
{
	l->rows = rows;
	l->stale = true;
}

static const track_row *row_of(const track_list *l, int index)
{
	return l->rows && index >= 0 && index < l->count ? &l->rows[index]
	                                                  : NULL;
}

/* The first track row holding the playing URI, -1 none. */
static int playing_row(const track_list *l)
{
	if (!playing_uri[0])
		return -1;
	for (int i = 0; i < l->count; i++) {
		const track_row *r = row_of(l, i);
		if ((!r || r->kind == TRACK_ROW_TRACK) &&
		    strcmp(track_at(l, i)->uri, playing_uri) == 0)
			return i;
	}
	return -1;
}

static bool is_header(const track_row *r)
{
	return r && r->kind == TRACK_ROW_HEADER;
}

/* The square button at the right of a header that has one (5.3): as tall
 * as the row less e1 above and below. */
static ui_rect header_button_rect(ui_rect row)
{
	int side = row.h - 2 * SP_1;
	return (ui_rect){ row.x + row.w - SP_1 - side, row.y + SP_1, side, side };
}

/* A row that opens something: a collection, an artist, a release. */
static bool is_collection(const track_row *r)
{
	return r && r->kind != TRACK_ROW_TRACK && r->kind != TRACK_ROW_HEADER;
}

void track_list_set_frame(track_list *l, list_frame frame)
{
	l->frame = frame;
}

void track_list_scroll_to(track_list *l, int first)
{
	int last = list_max_scroll_in(l->frame, l->count) / LIST_PITCH;
	l->first = first < 0 ? 0 : first > last ? last : first;
	l->scroll = l->first * LIST_PITCH;
	/* The focus is never left out of view by this. */
	if (!list_row_whole_in(l->frame, l->selected, l->scroll, l->count))
		l->first = list_align_in(l->frame, l->scroll, l->selected, l->count);
	l->scroll = l->first * LIST_PITCH;
	follow_window(l);
}

void track_list_extend(track_list *l, int count)
{
	int old = l->count;
	l->count = count < old ? old : count > TRACK_LIST_MAX ? TRACK_LIST_MAX
	                                                      : count;
	if (l->count == old)
		return;
	/* New rows inside the window need their text and covers. */
	if (old < l->base + TRACK_LIST_WINDOW) {
		l->moved = true;
		if (l->style == TRACK_LIST_THUMBS)
			offer_window(l, true);
	}
	follow_window(l);
}

/* --- Text -------------------------------------------------------------- */

static void parse(C2D_Text *text, C2D_TextBuf buf, const char *string)
{
	ui_parse(text, buf, string);
	C2D_TextOptimize(text);
}

static const char *track_name(const sp_track *t)
{
	return t->name[0] ? t->name : tr(STR_UNTITLED);
}

static const char *track_artist(const sp_track *t)
{
	return t->artist[0] ? t->artist : tr(STR_UNKNOWN_ARTIST);
}

/* Width of a row's text column. */
static int row_text_width(void)
{
	ui_rect row = list_row_rect(0);
	return row.x + row.w - SP_2 - list_text_x(row);
}

bool track_list_text_stale(const track_list *l)
{
	return l->stale || l->moved || l->parsed_lang != lang_get();
}

/* Lays out row `index` in its slot. */
static void parse_row(track_list *l, int index, int width)
{
	int w = index % TRACK_LIST_WINDOW;
	C2D_TextBufClear(l->buf[w]);
	l->slot_row[w] = index;
	const sp_track *t = track_at(l, index);
	const track_row *r = row_of(l, index);
	char text[16];
	if (is_header(r)) {
		/* A section's title alone, across the row (5.3). */
		parse(&l->duration[w], l->buf[w], "");
		l->duration_width[w] = 0;
		ui_rect row0 = list_row_rect(0);
		int room = row0.w - 2 * SP_1;
		if (r->button)
			room -= header_button_rect(row0).w + SP_2;
		ui_parse_fitted(&l->title[w], l->buf[w], l->scratch,
		                tr((str_id)r->index), TXT_CABEZA, room);
		parse(&l->artist[w], l->buf[w], "");
		if (l->style == TRACK_LIST_NUMBERS)
			parse(&l->number[w], l->buf[w], "");
		return;
	}
	/* A collection opens: a chevron. A track that is not on the card
	 * shows its state as an icon: no text. */
	if (is_collection(r))
		snprintf(text, sizeof(text), ">");
	else if (r && r->off)
		text[0] = '\0';
	else
		list_format_duration(t->duration_ms, text, sizeof(text));
	parse(&l->duration[w], l->buf[w], text);
	l->duration_width[w] = ui_text_width(&l->duration[w], TXT_META);
	/* The duration is never cut (5.3): the title makes room. */
	int title_width = width - ui_px_ceil(l->duration_width[w]) - SP_2;
	ui_parse_fitted(&l->title[w], l->buf[w], l->scratch, track_name(t),
	                TXT_CABEZA, title_width);
	char sub[192];
	if (r && r->search) {
		/* A search result says what it is: "Artist", "Album · <its
		 * artist>", "Playlist · <its owner>" (pathfinder gives no
		 * year). */
		if (r->kind == TRACK_ROW_ARTIST)
			snprintf(sub, sizeof(sub), "%s", tr(STR_RESULT_ARTIST));
		else if (r->kind == TRACK_ROW_ALBUM)
			snprintf(sub, sizeof(sub), tr(STR_RESULT_ALBUM_FMT),
			         track_artist(t));
		else if (t->artist[0])
			snprintf(sub, sizeof(sub), tr(STR_RESULT_PLAYLIST_FMT),
			         t->artist);
		else
			snprintf(sub, sizeof(sub), "%s", tr(STR_PLAYLIST_TYPE));
	} else if (r && r->release) {
		/* What it is and when: "Single · 2019", or the type alone. */
		const char *type = tr(artist_type_label(r->album_type));
		if (t->year > 0)
			snprintf(sub, sizeof(sub), tr(STR_RELEASE_FMT), type,
			         t->year);
		else
			snprintf(sub, sizeof(sub), "%s", type);
	} else if (is_collection(r)) {
		bool album = r->kind == TRACK_ROW_ALBUM;
		if (r->done < r->count)
			snprintf(sub, sizeof(sub),
			         tr(album ? STR_DLH_ALBUM_PROGRESS_FMT
			                  : STR_DLH_PLAYLIST_PROGRESS_FMT),
			         r->done, r->count);
		else
			snprintf(sub, sizeof(sub),
			         tr(album ? STR_DLH_ALBUM_FMT : STR_DLH_PLAYLIST_FMT),
			         r->count);
	} else if (index == l->current) {
		snprintf(sub, sizeof(sub), tr(STR_QUEUE_PLAYING_FMT),
		         track_artist(t));
	} else {
		snprintf(sub, sizeof(sub), "%s", track_artist(t));
	}
	ui_parse_fitted(&l->artist[w], l->buf[w], l->scratch, sub, TXT_CUERPO,
	                width);
	if (l->style == TRACK_LIST_NUMBERS) {
		snprintf(text, sizeof(text), "%d", index + 1);
		parse(&l->number[w], l->buf[w], text);
	}
}

/* A row keeps its text while it stays in the window, so a moving window
 * only lays out the rows that entered it: those on screen at once, the
 * rest a few per frame. */
void track_list_ensure_parsed(track_list *l)
{
	if (!track_list_text_stale(l))
		return;
	if (l->stale || l->parsed_lang != lang_get())
		for (int i = 0; i < TRACK_LIST_WINDOW; i++)
			l->slot_row[i] = -1;
	int width = row_text_width();
	int end = l->count - l->base > TRACK_LIST_WINDOW
	        ? l->base + TRACK_LIST_WINDOW : l->count;
	int top = first_row(l);
	int bottom = top + l->frame.rows + 1;
	int ahead = PARSE_AHEAD;
	bool pending = false;
	for (int index = l->base; index < end; index++) {
		if (l->slot_row[index % TRACK_LIST_WINDOW] == index)
			continue;
		if (index >= top && index <= bottom)
			parse_row(l, index, width);
		else if (ahead > 0) {
			ahead--;
			parse_row(l, index, width);
		} else
			pending = true;
	}
	l->parsed_lang = lang_get();
	l->stale = false;
	l->moved = pending;
}

/* --- State ------------------------------------------------------------- */

track_list_look track_list_get_look(const track_list *l)
{
	return (track_list_look){
		.selected = l->selected,
		.first = l->first,
		.scroll = l->scroll,
		.pressed = press_down(&l->press) ? l->press_index : -1,
		.edge = l->edge_frames > 0 ? l->edge_dir * EDGE_SHIFT : 0,
		.thumbs = l->thumbs.serial,
		.active = l->button_active,
		.current = l->current,
	};
}

bool track_list_same_look(const track_list_look *a, const track_list_look *b)
{
	return a->selected == b->selected && a->first == b->first &&
	       a->scroll == b->scroll && a->pressed == b->pressed &&
	       a->edge == b->edge && a->thumbs == b->thumbs &&
	       a->active == b->active && a->current == b->current;
}

void track_list_tick(track_list *l)
{
	if (!l->is_queue)
		track_list_set_current(l, playing_row(l));
	press_tick(&l->press);
	if (!press_down(&l->press))
		l->press_index = -1;
	if (l->edge_frames > 0)
		l->edge_frames--;
}

/* --- Input ------------------------------------------------------------- */

/* The buttons: focus `index` and bring the list to whole rows with it in
 * view (6.6), even when a drag left it cut. */
void track_list_focus(track_list *l, int index)
{
	list_fling_stop(&l->fling);
	l->selected = list_clamp(index, l->count);
	l->first = list_align_in(l->frame, l->scroll, l->selected, l->count);
	/* A section's first row brings its header along. */
	int row = l->first - l->frame.lead;
	if (row >= 0)
		l->first = track_row_show_header(l->rows, l->count, l->selected,
		                                 row) + l->frame.lead;
	/* The last row brings what trails it into view. */
	if (l->frame.tail && l->selected == l->count - 1)
		l->first = list_max_scroll_in(l->frame, l->count) / LIST_PITCH;
	l->scroll = l->first * LIST_PITCH;
	follow_window(l);
}

/* The list at `scroll` px, the window following. */
static void scroll_to_px(track_list *l, int scroll)
{
	l->scroll = scroll;
	int now_first = l->scroll / LIST_PITCH;
	if (now_first != l->first) {
		l->first = now_first;
		follow_window(l);
	}
}

/* 6.9: the list follows the stylus pixel for pixel. */
static void drag_to(track_list *l, int y)
{
	scroll_to_px(l, list_drag_scroll_in(l->frame, &l->drag, y, l->count));
}

/* 6.9: on lifting the stylus the list coasts on if it was moving, else it
 * stays where it is, rows cut or not; the focus stays on its row even if
 * that is now out of view. */
static void drag_end(track_list *l)
{
	l->drag.down = l->drag.dragging = false;
	list_fling_release(&l->fling);
}

/* One frame of inertia, up to either end. */
static void coast(track_list *l)
{
	if (!list_fling_active(&l->fling)) {
		list_fling_rest(&l->fling);
		return;
	}
	int scroll = l->scroll + list_fling_step(&l->fling);
	int max = list_max_scroll_in(l->frame, l->count);
	scroll = scroll < 0 ? 0 : scroll > max ? max : scroll;
	if (scroll == l->scroll)
		list_fling_stop(&l->fling);
	else
		scroll_to_px(l, scroll);
}

/* 6.6: the focus moves in the same frame; at an end, the focused row
 * nudges towards it instead. */
static void move_focus(track_list *l, int delta)
{
	bool bumped;
	int next = l->rows ? track_row_move(l->rows, l->count, l->selected,
	                                    delta, &bumped)
	                   : list_move(l->selected, delta, l->count, &bumped);
	/* Whole rows again, bumped or not. */
	track_list_focus(l, next);
	if (bumped) {
		l->edge_dir = delta < 0 ? -1 : 1;
		l->edge_frames = ANIM_EDGE;
	}
}

track_list_touch track_list_update_touch(track_list *l, u32 down, u32 held,
                                         u32 up)
{
	/* A touch catches a coasting list, and only that: what is under it
	 * does not answer. */
	bool caught = (down & KEY_TOUCH) && list_fling_active(&l->fling);
	if (down & ~(u32)KEY_TOUCH)
		list_fling_stop(&l->fling);
	if (!((held | up) & KEY_TOUCH))
		coast(l);
	if (up & KEY_TOUCH) {
		bool was_drag = l->drag.dragging;
		l->drag.down = false;
		if (was_drag) {
			drag_end(l);
			return TRACK_LIST_BUSY;
		}
	} else if (held & KEY_TOUCH) {
		touchPosition pos;
		hidTouchRead(&pos);
		if (down & KEY_TOUCH) {
			list_fling_begin(&l->fling, pos.py);
			/* Only from the list itself: the tab bar keeps its own
			 * touches. */
			if (list_area_contains_in(l->frame, pos.px, pos.py) && !tabbar_touching())
				list_drag_begin(&l->drag, pos.py, l->scroll);
		} else {
			list_fling_track(&l->fling, pos.py);
			if (list_drag_update(&l->drag, pos.py)) {
				/* A drag is not a tap: the row returns to rest
				 * without acting (6.4, 6.9). */
				if (l->touch.target >= 0) {
					press_cancel(&l->press);
					l->touch.target = -1;
				}
				drag_to(l, pos.py);
				return TRACK_LIST_BUSY;
			}
		}
	}

	int hit = -1;
	if ((held & KEY_TOUCH) && !caught) {
		touchPosition pos;
		hidTouchRead(&pos);
		hit = list_hit_row_in(l->frame, pos.px, pos.py, l->scroll,
		                      l->count);
		if (hit >= 0 && !track_row_on(l->rows, hit))
			hit = -1;
		/* A header answers on its button only. */
		if (hit >= 0 && is_header(row_of(l, hit)) &&
		    !ui_rect_contains(header_button_rect(
		                          list_row_at_in(l->frame, hit, l->scroll)),
		                      pos.px, pos.py))
			hit = -1;
	}
	int control;
	touch_event event = touch_track_update(&l->touch, (down & KEY_TOUCH) != 0,
	                                       (held & KEY_TOUCH) != 0,
	                                       (up & KEY_TOUCH) != 0, hit,
	                                       &control);
	switch (event) {
	case TOUCH_PRESS:
		press_begin(&l->press);
		l->press_index = control;
		break;
	case TOUCH_CANCEL:
		press_cancel(&l->press);
		break;
	case TOUCH_ACTIVATE:
		press_end(&l->press);
		if (control == l->selected)
			return TRACK_LIST_ACTIVATE;   /* tap the focused row */
		l->selected = control;  /* tap another: focus, list stays put */
		break;
	case TOUCH_NONE:
		break;
	}
	return l->touch.target >= 0 ? TRACK_LIST_BUSY : TRACK_LIST_IDLE;
}

bool track_list_realign(track_list *l, u32 down, u32 confirm_keys)
{
	u32 keys = KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT | confirm_keys;
	if (!(down & keys) || list_row_whole_in(l->frame, l->selected, l->scroll, l->count))
		return false;
	track_list_focus(l, l->selected);
	return true;
}

void track_list_navigate(track_list *l, u32 down)
{
	if (down & KEY_UP)
		move_focus(l, -1);
	else if (down & KEY_DOWN)
		move_focus(l, 1);
	else if (down & KEY_LEFT)
		move_focus(l, -l->frame.rows);
	else if (down & KEY_RIGHT)
		move_focus(l, l->frame.rows);
}

press_state *track_list_focused_press(track_list *l)
{
	l->press_index = l->selected;
	return &l->press;
}

void track_list_release(track_list *l)
{
	if (l->touch.target < 0)
		press_end(&l->press);
}

/* --- Drawing ----------------------------------------------------------- */

/* 5.3: the cover inside a 1 px `tinta` outline, or, while it loads or when
 * there is none, `capa_alta` with the note icon. Same size either way, so
 * nothing moves when the image arrives. `index` < 0: a skeleton row. */
static void draw_thumb(const track_list *l, ui_rect row, int index)
{
	C2D_Image image;
	bool shown = l && thumbs_client_image(&l->thumbs, index - l->base,
	                                      &image);
	ui_art(list_thumb_rect(row), shown ? &image : NULL);
}

/* The numbered variant of the square: same box and outline, `capa_alta`,
 * the position in `t_meta` (an album: every row shares the cover). */
static void draw_number(const track_list *l, ui_rect row, int index)
{
	ui_rect box = list_thumb_rect(row);
	ui_fill(box, COL_TINTA);
	ui_fill(ui_rect_inset(box, OUTLINE_W), COL_CAPA_ALTA);
	int w = index % TRACK_LIST_WINDOW;
	if (l->slot_row[w] == index)
		ui_text_centered(&l->number[w], box.x + box.w / 2,
		                 box.y + box.h / 2, TXT_META, COL_TEXTO_2);
}

/* A collection's or an artist's cover (5.3). In the downloads, with a
 * badge, the album or playlist icon, at its bottom left; a search result
 * has none, its second line says what it is. Without a cover the square
 * shows the note, as everywhere (the heart for Liked Songs, the user for
 * an artist), and no badge over it: the kind still reads without colour. */
static void draw_collection_cover(const track_list *l, ui_rect row, int index,
                       const track_row *r)
{
	ui_rect box = list_thumb_rect(row);
	C2D_Image image;
	bool shown = thumbs_client_image(&l->thumbs, index - l->base, &image);
	int badge_icon = r->kind == TRACK_ROW_ALBUM ? ICON_ALBUM : ICON_PLAYLIST;
	bool liked = strcmp(track_at(l, index)->uri, SP_LIKED_URI) == 0;
	ui_art_or(box, shown ? &image : NULL,
	          liked ? ICON_HEART
	                : r->kind == TRACK_ROW_ARTIST ? ICON_USER : ICON_NOTE);
	/* A release's second line says what it is: no badge either. */
	if (!shown || r->search || r->release)
		return;
	ui_rect badge = { box.x, box.y + box.h - ICON_S, ICON_S, ICON_S };
	ui_fill(badge, COL_TINTA);
	C2D_Image icon = icon_image(badge_icon);
	ui_icon(&icon, badge.x, badge.y, COL_TEXTO);
}

/* 5.3, a section's header: the row's room without a surface, its title
 * aligned with the thumbnails and resting on the bottom, over a 2 px
 * `clorofila` band as wide as the text. It never takes the focus. */
static void draw_header_row(const track_list *l, ui_rect row, int index,
                            const track_list_look *look)
{
	const track_row *r = row_of(l, index);
	if (r && r->button) {
		/* Its button: focus, press and nudge as any control (5.1). */
		bool focused = index == look->selected;
		ui_rect b = header_button_rect(focused
		    ? ui_rect_offset(row, 0, look->edge) : row);
		ui_control_look button = {
			.pressed = index == look->pressed,
			.focused = focused,
		};
		C2D_Image icon = icon_image(ICON_INFO);
		ui_icon_button(b, look->active ? UI_BUTTON_PRIMARY
		                               : UI_BUTTON_SECONDARY, button, &icon);
	}
	int w = index % TRACK_LIST_WINDOW;
	if (l->slot_row[w] != index)
		return;
	int h = ui_line_height(TXT_CABEZA);
	int cy = row.y + row.h - SP_2 - h / 2;
	int x = row.x + SP_1;
	ui_text(&l->title[w], x, cy, TXT_CABEZA, COL_TEXTO);
	int tw = ui_px_ceil(ui_text_width(&l->title[w], TXT_CABEZA));
	ui_fill((ui_rect){ x, row.y + row.h - 2, tw, 2 }, COL_CLOROFILA);
}

/* 7.16: in place of the playing track's cover, three still bars, the
 * Playing tab's mark. On the focused row they sit on its fill, in
 * `tinta`. */
static void draw_playing(ui_rect row, bool lit)
{
	static const int height[3] = { 11, 18, 8 };
	ui_rect box = list_thumb_rect(row);
	if (!lit) {
		ui_fill(box, COL_TINTA);
		ui_fill(ui_rect_inset(box, OUTLINE_W), COL_CAPA_ALTA);
	}
	int x = box.x + (box.w - (3 * 5 + 2 * 2)) / 2;
	int bottom = box.y + box.h - SP_2;
	for (int i = 0; i < 3; i++, x += 5 + 2)
		ui_fill((ui_rect){ x, bottom - height[i], 5, height[i] },
		        lit ? COL_TINTA : COL_CLOROFILA);
}

/* 5.3. `index` < 0 draws an empty skeleton row. */
static void draw_row(const track_list *l, ui_rect row, int index,
                     const track_list_look *look)
{
	if (l && is_header(row_of(l, index))) {
		draw_header_row(l, row, index, look);
		return;
	}
	bool focused = index >= 0 && index == look->selected;
	bool pressed = index >= 0 && index == look->pressed;
	if (focused)
		row = ui_rect_offset(row, 0, look->edge);
	u32 title_ink, meta_ink;
	row = ui_item_frame(row, focused, pressed, &title_ink, &meta_ink);
	const track_row *r = l ? row_of(l, index) : NULL;
	bool playing = index >= 0 && index == look->current;
	if (playing)
		draw_playing(row, focused || pressed);
	else if (is_collection(r))
		draw_collection_cover(l, row, index, r);
	else if (index >= 0 && l->style == TRACK_LIST_NUMBERS)
		draw_number(l, row, index);
	else
		draw_thumb(l, row, index);
	if (index < 0)
		return;
	/* Not on the card (6.1): `texto_off`, never focused. */
	if (r && r->off)
		title_ink = meta_ink = COL_TEXTO_OFF;
	/* 7.16: at rest, the playing title in `lima`, and the ones already
	 * played in the second colour. */
	if (!focused && !pressed) {
		if (playing)
			title_ink = COL_LIMA;
		else if (l->is_queue && index < look->current)
			title_ink = meta_ink;
	}

	/* Rows on screen are always inside the window (list_window_base). */
	int w = index % TRACK_LIST_WINDOW;
	if (l->slot_row[w] != index)
		return;
	int x = list_text_x(row);
	int title_cy = row.y + SP_1 + ui_line_height(TXT_CABEZA) / 2;
	int artist_cy = row.y + row.h - SP_1 - ui_line_height(TXT_CUERPO) / 2;
	ui_text(&l->title[w], x, title_cy, TXT_CABEZA, title_ink);
	ui_text(&l->artist[w], x, artist_cy, TXT_CUERPO, meta_ink);
	int duration_x = row.x + row.w - SP_2 - ui_px_ceil(l->duration_width[w]);
	ui_text(&l->duration[w], duration_x, title_cy, TXT_META, meta_ink);
	if (r && r->off) {
		/* Where it is instead of its length: queued, or failed. */
		C2D_Image icon = icon_image(r->state == DL_FAILED ? ICON_ERROR
		                                                  : ICON_QUEUED);
		ui_icon(&icon, row.x + row.w - SP_2 - ICON_S,
		        title_cy - ICON_S / 2, meta_ink);
	}
}

void track_list_draw(const track_list *l, const track_list_look *look)
{
	/* Mid-drag one more row peeks in at the bottom. The focused row goes
	 * last, so its nudge draws over its neighbours. */
	int from = list_first_row_in(l->frame, look->first);
	int last = look->first + l->frame.rows - l->frame.lead;
	if (last > l->count - 1)
		last = l->count - 1;
	for (int index = from; index <= last; index++)
		if (index != look->selected)
			draw_row(l, list_row_at_in(l->frame, index, look->scroll), index, look);
	if (look->selected >= from && look->selected <= last)
		draw_row(l, list_row_at_in(l->frame, look->selected,
		                        look->scroll),
		         look->selected, look);
	/* 5.11: only when the list does not fit. */
	if (l->count + l->frame.lead + l->frame.tail > l->frame.rows) {
		ui_fill(list_scroll_track_in(l->frame), COL_CAPA);
		ui_fill(list_scroll_thumb_in(l->frame, look->scroll, l->count),
		        COL_CLOROFILA);
	}
}

void track_list_draw_skeleton(list_frame frame)
{
	track_list_look none = { .selected = -1, .pressed = -1, .current = -1 };
	/* The lead's slots stay for what leads the list. */
	for (int slot = frame.lead; slot < frame.rows; slot++)
		draw_row(NULL, list_row_rect_in(frame, slot), -1, &none);
}
