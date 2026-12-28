#include "view_player.h"

#include "draw.h"
#include "icons.h"
#include "list_logic.h"
#include "login_logic.h"    /* login_notice_height */
#include "marquee_logic.h"
#include "player_logic.h"
#include "press_logic.h"
#include "theme.h"
#include "ui_font.h"

#include <citro2d.h>

#include <stdio.h>
#include <string.h>

#define STATIC_GLYPHS 768
/* The title, artist and album whole, and the queue position. */
#define TRACK_GLYPHS (3 * UI_FIELD_SIZE + 32)
#define TIME_GLYPHS 32
#define SCRATCH_GLYPHS UI_FIELD_SIZE

/* Touch control ids: the controls are their player_control, the links
 * LINK_CONTROL + their player_link, the download icon SAVE_CONTROL. */
#define LINK_CONTROL 10
#define SAVE_CONTROL 20

/* The button bar (STYLES.md 5.6). */
enum { GLYPH_A, GLYPH_B, GLYPH_X, GLYPH_Y, GLYPH_COUNT };
static const char *const glyph_letters[GLYPH_COUNT] = { "A", "B", "X", "Y" };
static const u32 glyph_colors[GLYPH_COUNT] = { COL_BTN_A, COL_BTN_B,
                                               COL_BTN_X, COL_BTN_Y };

static C2D_TextBuf static_buf, track_buf, time_buf, scratch_buf;

static C2D_Text idle_text, stage_text, finished_text, volume_label;
static C2D_Text failed_title, failed_body, seek_wait_text;
static C2D_Text letter_text[GLYPH_COUNT];
static C2D_Text hint_pause, hint_play, hint_retry, hint_back, hint_lyrics;
static C2D_Text hint_queue;
static C2D_Text title_text, artist_text, album_text, queue_text;
static C2D_Text elapsed_text, duration_text, saved_text;
static int volume_label_w;
/* The links' texts (title, artist, album, queue position) as parsed: each one's width, the
 * room it has, and when their marquees (5.15) started. */
static int text_w[PLAYER_LINK_COUNT], box_w[PLAYER_LINK_COUNT];
static u64 parsed_ms;

/* What was parsed, to parse again only on a change. */
static lang_id parsed_lang = LANG_COUNT;
static str_id parsed_stage = STR_COUNT;
static char parsed_error[256];
static unsigned parsed_serial = ~0u;
static int parsed_index = -1, parsed_count = -1;
static unsigned parsed_elapsed = ~0u, parsed_duration = ~0u;
static int parsed_saved = -1;

static char info_error[256];
static player_info info = { .stage = STR_PLAYER_ART_LOADING,
                            .error = info_error };
/* 9: the download share follows the clock, not every frame; so does the
 * share of the track's own download to the card. */
static player_download_sample download;
static int saved_shown;

static press_state press_control[PLAYER_CONTROL_COUNT];
static press_state press_link[PLAYER_LINK_COUNT];
static press_state press_save;
static press_state press_glyph[GLYPH_COUNT];
static touch_track touch = { -1 };
static player_action pending = PLAYER_ACTION_NONE;
static const press_state *pending_press;
static int loader_frames;
/* The bubble (5.9) after touching the progress bar before the whole track
 * has downloaded, or after X (view_player_notice): frames shown, or -1;
 * what it says, and whether that is good news or a refusal. */
static int bubble_frames = -1;
static str_id bubble_id = STR_PLAYER_SEEK_WAIT;
static bool bubble_ok;

static void show_bubble(str_id text, bool ok)
{
	if (text != bubble_id)
		parsed_stage = STR_COUNT;   /* parse_static parses it again */
	bubble_id = text;
	bubble_ok = ok;
	bubble_frames = 0;
}
/* The stylus on a bar: dragging the progress bar's handle (the track moves
 * when it lifts), or the volume (it follows at once); or still down on a
 * bar that went away (a new track), spent until it lifts. */
typedef enum { DRAG_NONE, DRAG_SEEK, DRAG_VOLUME, DRAG_SPENT } drag_kind;
static drag_kind drag = DRAG_NONE;
static int drag_value;     /* thousandths along the bar */
static int action_value;   /* for view_player_value */

typedef struct {
	player_phase phase;
	unsigned serial;
	int index, count;
	str_id stage;
	bool paused;
	unsigned elapsed, duration, download, volume;
	int seek;               /* the handle dragged, in thousandths, or -1 */
	bool seekable;          /* without it the bar has no handle */
	bool control[PLAYER_CONTROL_COUNT];
	bool has_prev, has_next, shuffle, shuffle_usable;
	queue_repeat repeat;
	bool link[PLAYER_LINK_COUNT];
	int rolls[PLAYER_LINK_COUNT];   /* -1: a text that fits, or none */
	bool glyph[GLYPH_COUNT];
	dl_button saved;
	int saved_pct;
	bool save_pressed;
	bool offline;
	int loader_step;
	str_id bubble;          /* the bubble's text, STR_COUNT when none */
} player_look;
static player_look drawn;
static bool drawn_valid;

/* --- Lifetime --------------------------------------------------------- */

bool view_player_init(void)
{
	static_buf = C2D_TextBufNew(STATIC_GLYPHS);
	track_buf = C2D_TextBufNew(TRACK_GLYPHS);
	time_buf = C2D_TextBufNew(TIME_GLYPHS);
	scratch_buf = C2D_TextBufNew(SCRATCH_GLYPHS);
	if (!static_buf || !track_buf || !time_buf || !scratch_buf) {
		view_player_exit();
		return false;
	}
	return true;
}

void view_player_exit(void)
{
	C2D_TextBuf *bufs[] = { &static_buf, &track_buf, &time_buf,
	                        &scratch_buf };
	for (size_t i = 0; i < sizeof(bufs) / sizeof(bufs[0]); i++) {
		if (*bufs[i])
			C2D_TextBufDelete(*bufs[i]);
		*bufs[i] = NULL;
	}
}

void view_player_enter(void)
{
	for (int i = 0; i < PLAYER_CONTROL_COUNT; i++)
		press_reset(&press_control[i]);
	for (int i = 0; i < PLAYER_LINK_COUNT; i++)
		press_reset(&press_link[i]);
	press_reset(&press_save);
	for (int i = 0; i < GLYPH_COUNT; i++)
		press_reset(&press_glyph[i]);
	touch.target = -1;
	pending = PLAYER_ACTION_NONE;
	pending_press = NULL;
	drag = DRAG_NONE;
	bubble_frames = -1;
	drawn_valid = false;
	/* A rolling text starts from rest again. */
	parsed_ms = osGetTime();
}

void view_player_set(const player_info *next)
{
	bool tick = next->elapsed_s != info.elapsed_s ||
	            next->phase != info.phase || next->serial != info.serial;
	/* The handle belonged to the track it was dragged on. */
	if (drag == DRAG_SEEK &&
	    (!next->seekable || next->serial != info.serial))
		drag = DRAG_SPENT;
	/* Once a second even while paused: the card's download goes on. */
	static int saved_frames;
	if (tick || next->saved != info.saved || ++saved_frames >= 60) {
		saved_frames = 0;
		saved_shown = next->saved == DL_BUTTON_PROGRESS ? next->saved_pct
		                                                : 0;
	}
	info = *next;
	snprintf(info_error, sizeof(info_error), "%s",
	         next->error ? next->error : "");
	info.error = info_error;
	player_sample_download(&download, tick, info.download_pct);
}

/* --- Text ------------------------------------------------------------- */

static void parse(C2D_Text *text, C2D_TextBuf buf, const char *string)
{
	ui_parse(text, buf, string);
	C2D_TextOptimize(text);
}

static void parse_fitted(C2D_Text *text, C2D_TextBuf buf, const char *string,
                         float scale, int width)
{
	ui_parse_fitted(text, buf, scratch_buf, string, scale, width);
}

/* A link's text starts at its zone's left edge, where the track's text
 * always was: the zone only makes the touch target TOUCH_MIN high. The
 * queue position keeps to the right margin. */
static int link_text_x(int link)
{
	ui_rect zone = player_link_rect(link);
	return link == PLAYER_LINK_QUEUE ? zone.x + zone.w - text_w[link]
	                                 : zone.x;
}

static int link_text_width(int link)
{
	return player_link_rect(link).w;
}

static void parse_static(void)
{
	C2D_TextBufClear(static_buf);
	parse(&idle_text, static_buf, tr(STR_PLAYER_IDLE));
	parse(&stage_text, static_buf, tr(info.stage));
	parse(&finished_text, static_buf, tr(STR_PLAYER_FINISHED_TITLE));
	parse(&volume_label, static_buf, tr(STR_PLAYER_VOLUME));
	volume_label_w = ui_px_ceil(ui_text_width(&volume_label, TXT_META));
	ui_rect notice = player_notice_rect();
	parse_fitted(&failed_title, static_buf, tr(STR_PLAYER_FAILED_TITLE),
	             TXT_CABEZA, notice.w - 2 * SP_3 - ICON_S - SP_1);
	parse_fitted(&seek_wait_text, static_buf, tr(bubble_id),
	             TXT_CUERPO,
	             SCREEN_BOTTOM_W - 2 * SP_2 - 2 * SP_3 - ICON_S - SP_1);
	parse(&failed_body, static_buf,
	      info.error[0] ? info.error : tr(STR_PLAYER_INTERRUPTED));
	for (int i = 0; i < GLYPH_COUNT; i++)
		parse(&letter_text[i], static_buf, glyph_letters[i]);
	parse(&hint_pause, static_buf, tr(STR_HINT_PAUSE));
	parse(&hint_play, static_buf, tr(STR_HINT_PLAY));
	parse(&hint_retry, static_buf, tr(STR_HINT_RETRY));
	parse(&hint_back, static_buf, tr(STR_HINT_BACK));
	parse(&hint_lyrics, static_buf, tr(STR_HINT_LYRICS));
	parse(&hint_queue, static_buf, tr(STR_HINT_QUEUE));
}

/* A link's whole string: one wider than `width` rolls inside it instead of
 * being cut. */
static void parse_link(int link, C2D_Text *text, const char *string,
                       float scale, int width)
{
	parse(text, track_buf, string);
	text_w[link] = ui_px_ceil(ui_text_width(text, scale));
	box_w[link] = width;
}

static void parse_track(void)
{
	C2D_TextBufClear(track_buf);
	if (!info.track)
		return;
	char queue[24];
	snprintf(queue, sizeof(queue), tr(STR_PLAYER_POSITION_FMT),
	         info.index + 1, info.count);
	parse_link(PLAYER_LINK_QUEUE, &queue_text, queue, TXT_META,
	           link_text_width(PLAYER_LINK_QUEUE));
	const char *name = info.track->name[0] ? info.track->name
	                                       : tr(STR_UNTITLED);
	const char *artist = info.track->artist[0] ? info.track->artist
	                                           : tr(STR_UNKNOWN_ARTIST);
	const char *album = info.track->album[0] ? info.track->album
	                                         : tr(STR_UNKNOWN_ALBUM);
	parse_link(PLAYER_LINK_TRACK, &title_text, name, TXT_CABEZA,
	           link_text_width(PLAYER_LINK_TRACK));
	parse_link(PLAYER_LINK_ARTIST, &artist_text, artist, TXT_CUERPO,
	           link_text_width(PLAYER_LINK_ARTIST));
	parse_link(PLAYER_LINK_ALBUM, &album_text, album, TXT_CUERPO,
	           link_text_width(PLAYER_LINK_ALBUM));
}

/* The time by the progress bar: where the dragged handle would take the
 * track, else where it is. */
static unsigned shown_elapsed(void)
{
	if (drag == DRAG_SEEK)
		return (unsigned)((unsigned long long)info.duration_s *
		                  (unsigned)drag_value / 1000u);
	return info.elapsed_s;
}

static void parse_times(void)
{
	C2D_TextBufClear(time_buf);
	char text[16];
	player_format_time(shown_elapsed(), text, sizeof(text));
	parse(&elapsed_text, time_buf, text);
	player_format_time(info.duration_s, text, sizeof(text));
	parse(&duration_text, time_buf, text);
	snprintf(text, sizeof(text), "%d%%", saved_shown);
	parse(&saved_text, time_buf, text);
}

static void ensure_parsed(void)
{
	bool lang_changed = parsed_lang != lang_get();
	if (lang_changed || parsed_stage != info.stage ||
	    strcmp(parsed_error, info.error) != 0) {
		parse_static();
		parsed_stage = info.stage;
		snprintf(parsed_error, sizeof(parsed_error), "%s", info.error);
	}
	if (lang_changed || parsed_serial != info.serial ||
	    parsed_index != info.index || parsed_count != info.count) {
		/* The marquees restart with the track, not when the queue
		 * grows under it. */
		if (lang_changed || parsed_serial != info.serial)
			parsed_ms = osGetTime();
		parse_track();
		parsed_serial = info.serial;
		parsed_index = info.index;
		parsed_count = info.count;
	}
	if (parsed_elapsed != shown_elapsed() ||
	    parsed_duration != info.duration_s || parsed_saved != saved_shown) {
		parse_times();
		parsed_elapsed = shown_elapsed();
		parsed_duration = info.duration_s;
		parsed_saved = saved_shown;
	}
	parsed_lang = lang_get();
}

/* --- State ------------------------------------------------------------ */

/* The controls, and with them the bars, are on screen. */
static bool has_controls(void)
{
	return info.phase == PLAYER_PHASE_PLAYING ||
	       info.phase == PLAYER_PHASE_FINISHED ||
	       info.phase == PLAYER_PHASE_RESTORED;
}

/* Previous and next also answer while a track loads and once it failed:
 * neither leaves the queue stuck on it. */
static bool has_skips(void)
{
	return has_controls() || info.phase == PLAYER_PHASE_LOADING ||
	       info.phase == PLAYER_PHASE_FAILED;
}

/* The failed track's notice, as tall as it always was, taller for a long
 * explanation. After ensure_parsed. */
static ui_rect failed_notice_rect(void)
{
	ui_rect notice = player_notice_rect();
	int fitted = login_notice_height(
		ui_px_ceil(ui_text_width(&failed_body, TXT_CUERPO)),
		notice.w - 2 * SP_3, ui_line_height(TXT_CUERPO),
		player_notice_max_h());
	if (fitted > notice.h)
		notice.h = fitted;
	return notice;
}

/* Its skip buttons show when the notice leaves them room; a long one has
 * the screen, and the D-pad still skips. */
static bool failed_skips_fit(void)
{
	ui_rect notice = failed_notice_rect();
	return notice.y + notice.h + SP_1 <=
	       player_failed_skip_rect(PLAYER_CONTROL_PREV).y;
}

/* The control under (x, y) where this phase draws it. */
static int hit_control(int x, int y)
{
	if (info.phase != PLAYER_PHASE_FAILED)
		return player_hit_test(x, y);
	for (int i = PLAYER_CONTROL_PREV; i <= PLAYER_CONTROL_NEXT; i++)
		if (i != PLAYER_CONTROL_PLAY && failed_skips_fit() &&
		    ui_rect_contains(player_failed_skip_rect(i), x, y))
			return i;
	return PLAYER_CONTROL_NONE;
}

static bool control_enabled(int control)
{
	switch (control) {
	case PLAYER_CONTROL_PREV:
		return has_skips() && info.has_prev;
	case PLAYER_CONTROL_NEXT:
		return has_skips() && info.has_next;
	case PLAYER_CONTROL_SHUFFLE:
		return has_controls() && info.shuffle_usable;
	default:
		return has_controls();
	}
}

/* There is a queue to open, whatever became of its track. Idle, what is
 * left of one belongs to a session that ended. */
static bool has_queue(void)
{
	return info.phase != PLAYER_PHASE_IDLE && info.count > 0;
}

/* A link answers while the track's text shows, the artist and the album
 * only when the track names them. */
static bool link_enabled(int link)
{
	if (!player_links_enabled(info.phase) || !info.track)
		return false;
	switch (link) {
	case PLAYER_LINK_ARTIST:
		return info.track->artist_uri[0] != '\0' && !info.offline;
	case PLAYER_LINK_ALBUM:
		return info.track->album_uri[0] != '\0' && !info.offline;
	default:
		return true;
	}
}

/* The download icon shows with the track's text; it acts, like X, while
 * the track is not on the card nor on its way there. */
static bool save_shown(void)
{
	return player_links_enabled(info.phase) && info.track;
}

static bool save_enabled(void)
{
	return save_shown() && !info.offline &&
	       (info.saved == DL_BUTTON_DOWNLOAD ||
	                        info.saved == DL_BUTTON_RETRY);
}

static player_look current_look(void)
{
	player_look look = {
		.phase = info.phase,
		.serial = info.serial,
		.index = info.index,
		.count = info.count,
		.has_prev = info.has_prev,
		.has_next = info.has_next,
		.shuffle = info.shuffle,
		.shuffle_usable = info.shuffle_usable,
		.repeat = info.repeat,
		.stage = info.stage,
		.paused = info.paused,
		.elapsed = shown_elapsed(),
		.duration = info.duration_s,
		.seek = drag == DRAG_SEEK ? drag_value : -1,
		.seekable = info.seekable,
		.download = download.shown,
		.volume = info.volume_pct,
		.loader_step = info.phase == PLAYER_PHASE_LOADING
		               ? loader_frames / LOADER_STEP : 0,
		.bubble = bubble_frames >= 0 ? bubble_id : STR_COUNT,
		.saved = save_shown() ? info.saved : (dl_button)-1,
		.offline = info.offline,
		.saved_pct = saved_shown,
		.save_pressed = press_down(&press_save),
	};
	for (int i = 0; i < PLAYER_CONTROL_COUNT; i++)
		look.control[i] = press_down(&press_control[i]);
	/* Only where the track's text shows: nothing else rolls. */
	bool texts = player_links_enabled(info.phase) && info.track;
	unsigned ms = (unsigned)(osGetTime() - parsed_ms);
	for (int i = 0; i < PLAYER_LINK_COUNT; i++) {
		look.link[i] = press_down(&press_link[i]);
		look.rolls[i] = texts ? marquee_roll(ms, text_w[i], box_w[i]) : -1;
	}
	for (int i = 0; i < GLYPH_COUNT; i++)
		look.glyph[i] = press_down(&press_glyph[i]);
	return look;
}

static bool same_look(const player_look *a, const player_look *b)
{
	if (a->phase != b->phase || a->serial != b->serial ||
	    a->index != b->index || a->count != b->count ||
	    a->stage != b->stage || a->paused != b->paused ||
	    a->elapsed != b->elapsed || a->duration != b->duration ||
	    a->download != b->download || a->volume != b->volume ||
	    a->seek != b->seek || a->loader_step != b->loader_step ||
	    a->bubble != b->bubble || a->saved != b->saved ||
	    a->saved_pct != b->saved_pct || a->save_pressed != b->save_pressed ||
	    a->offline != b->offline || a->seekable != b->seekable ||
	    a->has_prev != b->has_prev || a->has_next != b->has_next ||
	    a->shuffle != b->shuffle ||
	    a->shuffle_usable != b->shuffle_usable || a->repeat != b->repeat)
		return false;
	for (int i = 0; i < PLAYER_CONTROL_COUNT; i++)
		if (a->control[i] != b->control[i])
			return false;
	/* 9: the links repaint on being pressed and released, and as a text
	 * that rolls moves. */
	for (int i = 0; i < PLAYER_LINK_COUNT; i++)
		if (a->link[i] != b->link[i] || a->rolls[i] != b->rolls[i])
			return false;
	for (int i = 0; i < GLYPH_COUNT; i++)
		if (a->glyph[i] != b->glyph[i])
			return false;
	return true;
}

static void tick(void)
{
	for (int i = 0; i < PLAYER_CONTROL_COUNT; i++)
		press_tick(&press_control[i]);
	for (int i = 0; i < PLAYER_LINK_COUNT; i++)
		press_tick(&press_link[i]);
	press_tick(&press_save);
	for (int i = 0; i < GLYPH_COUNT; i++)
		press_tick(&press_glyph[i]);
	if (info.phase == PLAYER_PHASE_LOADING)
		loader_frames++;
	/* 5.9: shown BUBBLE_SHOW frames, gone without a transition. */
	if (bubble_frames >= 0 && ++bubble_frames >= BUBBLE_SHOW)
		bubble_frames = -1;
}

/* --- Input ------------------------------------------------------------ */

static player_action link_action(int link)
{
	switch (link) {
	case PLAYER_LINK_ARTIST:
		return PLAYER_ACTION_OPEN_ARTIST;
	case PLAYER_LINK_ALBUM:
		return PLAYER_ACTION_OPEN_ALBUM;
	case PLAYER_LINK_QUEUE:
		return PLAYER_ACTION_OPEN_QUEUE;
	default:
		return PLAYER_ACTION_OPEN_TRACK;
	}
}

static player_action control_action(int control)
{
	switch (control) {
	case PLAYER_CONTROL_PREV:
		return PLAYER_ACTION_PREV;
	case PLAYER_CONTROL_NEXT:
		return PLAYER_ACTION_NEXT;
	case PLAYER_CONTROL_SHUFFLE:
		return PLAYER_ACTION_SHUFFLE;
	case PLAYER_CONTROL_REPEAT:
		return PLAYER_ACTION_REPEAT;
	default:
		return PLAYER_ACTION_TOGGLE;
	}
}

/* Pausing answers in the same frame (6.8), as do shuffle and repeat;
 * anything that loads a track takes the screens over, so it waits for the
 * press to be seen. */
static bool loads_track(player_action action)
{
	if (action == PLAYER_ACTION_SHUFFLE || action == PLAYER_ACTION_REPEAT)
		return false;
	return action != PLAYER_ACTION_TOGGLE ||
	       info.phase != PLAYER_PHASE_PLAYING;
}

static void queue(player_action action, const press_state *press)
{
	pending = action;
	pending_press = press;
}

static void release_keys(u32 up)
{
	if (touch.target < 0) {
		if (up & KEY_A)
			press_end(&press_control[PLAYER_CONTROL_PLAY]);
		if (up & KEY_DLEFT)
			press_end(&press_control[PLAYER_CONTROL_PREV]);
		if (up & KEY_DRIGHT)
			press_end(&press_control[PLAYER_CONTROL_NEXT]);
	}
	if (up & KEY_A)
		press_end(&press_glyph[GLYPH_A]);
	if (up & KEY_B)
		press_end(&press_glyph[GLYPH_B]);
	if (up & KEY_X)
		press_end(&press_glyph[GLYPH_X]);
	if (up & KEY_Y)
		press_end(&press_glyph[GLYPH_Y]);
}

/* Returns the action to run now, if any; sets `*owned` while the stylus
 * owns the input. */
static player_action handle_touch(u32 down, u32 held, u32 up, bool *owned)
{
	int hit = -1;
	if (held & KEY_TOUCH) {
		touchPosition pos;
		hidTouchRead(&pos);
		hit = hit_control(pos.px, pos.py);
		if (hit >= 0 && !control_enabled(hit))
			hit = -1;
		if (hit < 0) {
			bool enabled[PLAYER_LINK_COUNT];
			for (int i = 0; i < PLAYER_LINK_COUNT; i++)
				enabled[i] = link_enabled(i);
			int link = player_link_hit(pos.px, pos.py, enabled);
			if (link >= 0)
				hit = LINK_CONTROL + link;
			else if (save_enabled() &&
			         ui_rect_contains(player_download_rect(), pos.px,
			                          pos.py))
				hit = SAVE_CONTROL;
		}
	}
	int control = -1;
	touch_event event = touch_track_update(&touch, (down & KEY_TOUCH) != 0,
	                                       (held & KEY_TOUCH) != 0,
	                                       (up & KEY_TOUCH) != 0, hit,
	                                       &control);
	player_action now = PLAYER_ACTION_NONE;
	if (event == TOUCH_NONE || control < 0) {
		*owned = touch.target >= 0;
		return now;
	}
	bool save = control == SAVE_CONTROL;
	bool link = !save && control >= LINK_CONTROL;
	press_state *press = save ? &press_save
	                     : link ? &press_link[control - LINK_CONTROL]
	                            : &press_control[control];
	switch (event) {
	case TOUCH_PRESS:
		press_begin(press);
		break;
	case TOUCH_CANCEL:
		press_cancel(press);
		break;
	case TOUCH_ACTIVATE: {
		press_end(press);
		if (save) {
			queue(PLAYER_ACTION_DOWNLOAD, press);
			break;
		}
		if (link) {
			/* A detail takes the screen over: once the press is seen. */
			queue(link_action(control - LINK_CONTROL), press);
			break;
		}
		player_action action = control_action(control);
		if (loads_track(action))
			queue(action, &press_control[control]);
		else
			now = action;
		break;
	}
	case TOUCH_NONE:
		break;
	}
	*owned = touch.target >= 0;
	return now;
}

/* The stylus on the bars, before the buttons and links: a press in a bar's
 * zone (player_logic.h) drags it until the stylus lifts, wherever it goes
 * meanwhile. Returns the action to run now; sets `*owned` while a drag
 * has the input. */
static player_action handle_bars(u32 down, u32 held, bool *owned)
{
	*owned = false;
	if (drag == DRAG_NONE) {
		if (!(down & KEY_TOUCH) || touch.target >= 0)
			return PLAYER_ACTION_NONE;
		touchPosition pos;
		hidTouchRead(&pos);
		bool on_seek = ui_rect_contains(player_seek_zone(volume_label_w),
		                                pos.px, pos.py);
		if (on_seek && info.seekable) {
			drag = DRAG_SEEK;
		} else if (on_seek && info.phase == PLAYER_PHASE_PLAYING) {
			/* Still downloading: the track cannot move yet. The press
			 * is spent and a bubble says to wait for 100%. */
			drag = DRAG_SPENT;
			show_bubble(STR_PLAYER_SEEK_WAIT, false);
		} else if (has_controls() &&
		         ui_rect_contains(player_volume_zone(volume_label_w),
		                          pos.px, pos.py)) {
			drag = DRAG_VOLUME;
		} else {
			return PLAYER_ACTION_NONE;
		}
		drag_value = -1;
	}
	*owned = true;
	if (!(held & KEY_TOUCH)) {
		/* Lifted: there is no position this frame, the last one counts. */
		drag_kind was = drag;
		drag = DRAG_NONE;
		if (was == DRAG_SEEK && drag_value >= 0) {
			action_value = drag_value;
			return PLAYER_ACTION_SEEK;
		}
		return PLAYER_ACTION_NONE;
	}
	if (drag == DRAG_SPENT)
		return PLAYER_ACTION_NONE;
	touchPosition pos;
	hidTouchRead(&pos);
	if (drag == DRAG_SEEK) {
		drag_value = player_bar_permille(player_progress_rect(), pos.px);
		return PLAYER_ACTION_NONE;
	}
	int value = player_bar_permille(player_volume_rect(volume_label_w),
	                                pos.px);
	if (value == drag_value)
		return PLAYER_ACTION_NONE;
	drag_value = action_value = value;
	return PLAYER_ACTION_VOLUME_SET;
}

/* A physical button on a control (6.5): the control shows the press. */
static player_action press_key(int control, int glyph)
{
	press_begin(&press_control[control]);
	if (glyph >= 0)
		press_begin(&press_glyph[glyph]);
	player_action action = control_action(control);
	if (!loads_track(action))
		return action;
	queue(action, &press_control[control]);
	return PLAYER_ACTION_NONE;
}

player_action view_player_update(u32 down)
{
	u32 held = hidKeysHeld();
	u32 up = hidKeysUp();
	ensure_parsed();
	tick();
	release_keys(up);

	if (pending != PLAYER_ACTION_NONE) {
		if (!press_shown(pending_press))
			return PLAYER_ACTION_NONE;
		player_action action = pending;
		pending = PLAYER_ACTION_NONE;
		pending_press = NULL;
		return action;
	}

	bool owned;
	player_action bar = handle_bars(down, held, &owned);
	if (owned)
		return bar;
	player_action now = handle_touch(down, held, up, &owned);
	if (now != PLAYER_ACTION_NONE || owned || pending != PLAYER_ACTION_NONE)
		return now;

	if (down & KEY_A) {
		if (info.phase == PLAYER_PHASE_FAILED) {
			/* No control on screen: the glyph shows the press. */
			press_begin(&press_glyph[GLYPH_A]);
			queue(PLAYER_ACTION_TOGGLE, &press_glyph[GLYPH_A]);
			return PLAYER_ACTION_NONE;
		}
		if (control_enabled(PLAYER_CONTROL_PLAY))
			return press_key(PLAYER_CONTROL_PLAY, GLYPH_A);
	}
	/* The D-pad only, here and for the volume below: the Circle Pad
	 * scrolls the lyrics, and a diagonal must not skip the track. */
	if ((down & KEY_DLEFT) && control_enabled(PLAYER_CONTROL_PREV))
		return press_key(PLAYER_CONTROL_PREV, -1);
	if ((down & KEY_DRIGHT) && control_enabled(PLAYER_CONTROL_NEXT))
		return press_key(PLAYER_CONTROL_NEXT, -1);
	/* 6.7: the bar follows in the same frame. */
	if (down & KEY_DUP)
		return PLAYER_ACTION_VOLUME_UP;
	if (down & KEY_DDOWN)
		return PLAYER_ACTION_VOLUME_DOWN;
	if (down & KEY_B) {
		press_begin(&press_glyph[GLYPH_B]);
		queue(PLAYER_ACTION_BACK, &press_glyph[GLYPH_B]);
		return PLAYER_ACTION_NONE;
	}
	if (down & KEY_SELECT)
		return PLAYER_ACTION_LANGUAGE;
	if ((down & KEY_X) && save_shown()) {
		press_begin(&press_glyph[GLYPH_X]);
		return PLAYER_ACTION_LYRICS;
	} else if ((down & KEY_Y) && has_queue()) {
		press_begin(&press_glyph[GLYPH_Y]);
		queue(PLAYER_ACTION_OPEN_QUEUE, &press_glyph[GLYPH_Y]);
	}
	return PLAYER_ACTION_NONE;
}

void view_player_notice(str_id text, bool ok)
{
	show_bubble(text, ok);
}

int view_player_value(void)
{
	return action_value;
}

bool view_player_dirty(void)
{
	if (!drawn_valid || parsed_lang != lang_get())
		return true;
	player_look look = current_look();
	return !same_look(&look, &drawn);
}

/* --- Drawing ---------------------------------------------------------- */

/* A link (STYLES.md 5.14): text, not a button. At rest it is
 * plain text in `rest`; pressed (6.3) the text turns `lima` and gets a
 * BEVEL_W underline in the same colour, with no panel and no shift, so it
 * still reads as the text it was. `lima` is the accent that keeps 4.5:1
 * on both background tones (2.6). `roll` >= 0: a text wider than its room,
 * rolled that far inside it (5.15). */
static void draw_link(int link, const C2D_Text *text, float scale,
                      bool pressed, u32 rest, int roll)
{
	ui_rect zone = player_link_rect(link);
	int x = link_text_x(link);
	int cy = zone.y + zone.h / 2;
	u32 ink = pressed ? COL_LIMA : rest;
	if (roll < 0)
		ui_text(text, x, cy, scale, ink);
	else
		ui_text_marquee(text, x, cy, scale, ink, box_w[link], roll,
		                SCREEN_BOTTOM_W);
	if (pressed) {
		ui_rect line = { x, cy + ui_line_height(scale) / 2,
		                 roll < 0 ? text_w[link] : box_w[link], BEVEL_W };
		ui_fill(line, COL_LIMA);
	}
}

/* Where the track is in the downloads, still (9): an arrow to download
 * it (or try again), a clock while queued, the share while downloading,
 * a check once on the card. Pressed like a link: `lima`. */
static void draw_saved(const player_look *look)
{
	ui_rect zone = player_download_rect();
	int cx = zone.x + zone.w / 2, cy = zone.y + zone.h / 2;
	u32 ink = look->save_pressed ? COL_LIMA : COL_TEXTO_2;
	icon_id id;
	switch (look->saved) {
	case DL_BUTTON_PROGRESS:
		ui_text_centered(&saved_text, cx, cy, TXT_META, ink);
		return;
	case DL_BUTTON_QUEUED:
		id = ICON_QUEUED;
		break;
	case DL_BUTTON_REMOVE:
	case DL_BUTTON_HELD:
		id = ICON_DOWNLOADED;
		ink = COL_LIMA;
		break;
	default:
		id = ICON_DOWNLOAD;
		break;
	}
	C2D_Image icon = icon_image(id);
	ui_icon(&icon, cx - ICON_S / 2, cy - ICON_S / 2, ink);
}

static void draw_track(const player_look *look)
{
	draw_link(PLAYER_LINK_TRACK, &title_text, TXT_CABEZA,
	          look->link[PLAYER_LINK_TRACK], COL_TEXTO,
	          look->rolls[PLAYER_LINK_TRACK]);
	draw_link(PLAYER_LINK_QUEUE, &queue_text, TXT_META,
	          look->link[PLAYER_LINK_QUEUE], COL_TEXTO_2,
	          look->rolls[PLAYER_LINK_QUEUE]);
	draw_link(PLAYER_LINK_ARTIST, &artist_text, TXT_CUERPO,
	          look->link[PLAYER_LINK_ARTIST], COL_TEXTO_2,
	          look->rolls[PLAYER_LINK_ARTIST]);
	draw_link(PLAYER_LINK_ALBUM, &album_text, TXT_CUERPO,
	          look->link[PLAYER_LINK_ALBUM], COL_TEXTO_2,
	          look->rolls[PLAYER_LINK_ALBUM]);
	draw_saved(look);
}

/* Shuffle or repeat: a secondary button, and while on a `clorofila` one
 * with a mark under its icon (5.2). */
static void draw_mode(const player_look *look, int control, bool on,
                      icon_id id)
{
	ui_control_look button = {
		.pressed = look->control[control],
		.disabled = !control_enabled(control),
	};
	ui_rect r = player_control_rect(control);
	C2D_Image icon = icon_image(id);
	on = on && !button.disabled;
	ui_icon_button(r, on ? UI_BUTTON_PRIMARY : UI_BUTTON_SECONDARY, button,
	               &icon);
	if (!on)
		return;
	if (button.pressed)
		r = ui_rect_offset(r, PRESS_SHIFT, PRESS_SHIFT);
	ui_fill(player_mark_rect(r), COL_TINTA);
}

/* Previous and next alone, at `rect`'s place for each. */
static void draw_skips(const player_look *look, ui_rect (*rect)(int))
{
	for (int i = PLAYER_CONTROL_PREV; i <= PLAYER_CONTROL_NEXT; i++) {
		if (i == PLAYER_CONTROL_PLAY)
			continue;
		ui_control_look button = {
			.pressed = look->control[i],
			.disabled = !control_enabled(i),
		};
		C2D_Image icon = icon_m_image(i == PLAYER_CONTROL_PREV ? ICON_M_PREV
		                                                      : ICON_M_NEXT);
		ui_icon_button(rect(i), UI_BUTTON_SECONDARY, button, &icon);
	}
}

static void draw_controls(const player_look *look)
{
	static const icon_m_id control_icons[] = {
		ICON_M_PREV, ICON_M_PLAY, ICON_M_NEXT
	};
	for (int i = 0; i <= PLAYER_CONTROL_NEXT; i++) {
		ui_control_look button = {
			.pressed = look->control[i],
			.disabled = !control_enabled(i),
		};
		icon_m_id id = control_icons[i];
		if (i == PLAYER_CONTROL_PLAY &&
		    look->phase == PLAYER_PHASE_PLAYING && !look->paused)
			id = ICON_M_PAUSE;
		C2D_Image icon = icon_m_image(id);
		ui_icon_button(player_control_rect(i),
		               i == PLAYER_CONTROL_PLAY ? UI_BUTTON_PRIMARY
		                                        : UI_BUTTON_SECONDARY,
		               button, &icon);
	}
	draw_mode(look, PLAYER_CONTROL_SHUFFLE,
	          look->shuffle && look->shuffle_usable, ICON_SHUFFLE);
	draw_mode(look, PLAYER_CONTROL_REPEAT, look->repeat != QUEUE_REPEAT_OFF,
	          look->repeat == QUEUE_REPEAT_TRACK ? ICON_REPEAT_ONE
	                                             : ICON_REPEAT);
}

static void draw_bars(const player_look *look)
{
	int cy = player_times_cy();
	if (look->phase == PLAYER_PHASE_FINISHED) {
		ui_text(&finished_text, SP_2, cy, TXT_META, COL_TEXTO_2);
	} else {
		ui_text(&elapsed_text, SP_2, cy, TXT_META, COL_TEXTO_2);
		int w = ui_px_ceil(ui_text_width(&duration_text, TXT_META));
		ui_text(&duration_text, SCREEN_BOTTOM_W - SP_2 - w, cy, TXT_META,
		        COL_TEXTO_2);
	}
	int progress = look->seek >= 0
	               ? look->seek
	               : player_progress_permille(
	                     look->phase == PLAYER_PHASE_FINISHED, look->elapsed,
	                     look->duration);
	/* 5.4: a handle only on a bar that can be dragged. */
	ui_progress(player_progress_rect(),
	            player_permille(look->download, 100), progress,
	            look->seek >= 0 ? UI_HANDLE_PRESSED
	            : look->seekable ? UI_HANDLE_REST : UI_HANDLE_NONE);

	ui_rect volume = player_volume_rect(volume_label_w);
	ui_text(&volume_label, SP_2, volume.y + volume.h / 2, TXT_META,
	        COL_TEXTO_2);
	ui_progress(volume, -1, player_permille(look->volume, 100),
	            UI_HANDLE_NONE);
}

static void draw_hints(const player_look *look)
{
	ui_hint hints[GLYPH_COUNT];
	int n = 0;
	const C2D_Text *a_label = NULL;
	switch (look->phase) {
	case PLAYER_PHASE_PLAYING:
		a_label = look->paused ? &hint_play : &hint_pause;
		break;
	case PLAYER_PHASE_FINISHED:
	case PLAYER_PHASE_RESTORED:
		a_label = &hint_play;
		break;
	case PLAYER_PHASE_FAILED:
		a_label = &hint_retry;
		break;
	default:
		break;
	}
	if (a_label)
		hints[n++] = (ui_hint){ &letter_text[GLYPH_A], a_label,
		                        glyph_colors[GLYPH_A],
		                        look->glyph[GLYPH_A], NULL };
	/* With a track's text on screen (save_shown). */
	if (look->saved != (dl_button)-1)
		hints[n++] = (ui_hint){ &letter_text[GLYPH_X], &hint_lyrics,
		                        glyph_colors[GLYPH_X],
		                        look->glyph[GLYPH_X], NULL };
	if (has_queue())
		hints[n++] = (ui_hint){ &letter_text[GLYPH_Y], &hint_queue,
		                        glyph_colors[GLYPH_Y],
		                        look->glyph[GLYPH_Y], NULL };
	hints[n++] = (ui_hint){ &letter_text[GLYPH_B], &hint_back,
	                        glyph_colors[GLYPH_B], look->glyph[GLYPH_B], NULL };
	/* 5.6: four actions that do not fit lose the last one's label. */
	int width = 0;
	for (int i = 0; i < n; i++)
		width += ui_glyph_width(hints[i].letter) + SP_1 +
		         ui_px_ceil(ui_text_width(hints[i].label, TXT_META)) +
		         (i ? SP_3 : 0);
	if (width > SCREEN_BOTTOM_W - 2 * SP_2)
		hints[n - 1].label = NULL;
	ui_button_bar(player_hints_rect(), hints, n);
}

void view_player_draw_bottom(void)
{
	ensure_parsed();
	player_look look = current_look();
	int middle = (TAB_H + SCREEN_H - BAR_H) / 2;

	switch (look.phase) {
	case PLAYER_PHASE_IDLE:
		/* A single message: centred (3.3). */
		ui_text_centered(&idle_text, SCREEN_BOTTOM_W / 2, middle,
		                 TXT_CUERPO, COL_TEXTO);
		break;
	case PLAYER_PHASE_FAILED: {
		C2D_Image icon = icon_image(ICON_ERROR);
		ui_notice(failed_notice_rect(), true, &icon, &failed_title,
		          &failed_body);
		if (failed_skips_fit() && (look.has_prev || look.has_next))
			draw_skips(&look, player_failed_skip_rect);
		break;
	}
	case PLAYER_PHASE_LOADING: {
		/* Waiting, with no audio yet: the indicator is allowed (5.7). */
		draw_track(&look);
		int cy = PLAYER_CONTROLS_TOP + BTN_PLAY / 2;
		ui_loader(SCREEN_BOTTOM_W / 2, cy, look.loader_step);
		/* Under the skip buttons, not between them. */
		draw_skips(&look, player_control_rect);
		ui_text_centered(&stage_text, SCREEN_BOTTOM_W / 2,
		                 player_times_cy() + SP_2, TXT_CUERPO, COL_TEXTO);
		break;
	}
	default:
		draw_track(&look);
		draw_controls(&look);
		draw_bars(&look);
		break;
	}
	draw_hints(&look);
	if (look.bubble != STR_COUNT) {
		C2D_Image icon = icon_image(bubble_ok ? ICON_NOTE : ICON_ERROR);
		ui_bubble(list_bubble_rect(ui_bubble_content_width(&seek_wait_text)),
		          &icon, &seek_wait_text);
	}

	drawn = look;
	drawn_valid = true;
}
