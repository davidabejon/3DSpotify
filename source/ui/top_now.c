#include "top_now.h"

#include "draw.h"
#include "icons.h"
#include "lang.h"
#include "marquee_logic.h"
#include "now_layout.h"
#include "player_logic.h"
#include "theme.h"
#include "ui_font.h"

#include <citro2d.h>

#include <stdio.h>

#define STATIC_GLYPHS 64
#define TRACK_GLYPHS (3 * UI_FIELD_SIZE)
#define TIME_GLYPHS 24
/* The title and up to two lines under it. */
#define HEADER_TEXTS 3

static C2D_TextBuf static_buf, track_buf, time_buf;
static C2D_Text finished_text;
static C2D_Text title_text, artist_text, album_text;
static C2D_Text elapsed_text, duration_text;
static bool has_album;
/* Each header text's width, title first, and when they were parsed: the
 * start of their marquees (5.15). */
static int text_w[HEADER_TEXTS];
static u64 parsed_ms;

/* What was parsed, to parse again only on a change. */
static lang_id parsed_lang = LANG_COUNT;
static unsigned parsed_serial = ~0u;
static const sp_track *parsed_track;
static unsigned parsed_elapsed = ~0u, parsed_duration = ~0u;

static player_info info;
static player_download_sample download;

typedef struct {
	bool big;
	player_phase phase;
	unsigned serial;
	unsigned elapsed, duration, download;
	lang_id lang;
	int rolls[HEADER_TEXTS];   /* -1: a text that fits, or none */
} now_look;
static now_look drawn;
static bool drawn_valid;

/* --- Lifetime --------------------------------------------------------- */

bool top_now_init(void)
{
	static_buf = C2D_TextBufNew(STATIC_GLYPHS);
	track_buf = C2D_TextBufNew(TRACK_GLYPHS);
	time_buf = C2D_TextBufNew(TIME_GLYPHS);
	if (!static_buf || !track_buf || !time_buf) {
		top_now_exit();
		return false;
	}
	return true;
}

void top_now_exit(void)
{
	C2D_TextBuf *bufs[] = { &static_buf, &track_buf, &time_buf };
	for (size_t i = 0; i < sizeof(bufs) / sizeof(bufs[0]); i++) {
		if (*bufs[i])
			C2D_TextBufDelete(*bufs[i]);
		*bufs[i] = NULL;
	}
	parsed_lang = LANG_COUNT;
	parsed_serial = ~0u;
	parsed_track = NULL;
	parsed_elapsed = parsed_duration = ~0u;
	drawn_valid = false;
}

void top_now_set(const player_info *next)
{
	bool tick = next->elapsed_s != info.elapsed_s ||
	            next->phase != info.phase || next->serial != info.serial;
	info = *next;
	/* Only the fields above are read: the error and the stage belong to
	 * the bottom screen. */
	info.error = NULL;
	player_sample_download(&download, tick, info.download_pct);
}

void top_now_invalidate(void)
{
	drawn_valid = false;
}

/* --- Text ------------------------------------------------------------- */

static void parse(C2D_Text *text, C2D_TextBuf buf, const char *string)
{
	ui_parse(text, buf, string);
	C2D_TextOptimize(text);
}

/* The whole string: one too wide for the column rolls instead of being
 * cut, as on a detail's card. */
static void parse_header(C2D_Text *text, int i, const char *string,
                         float scale)
{
	parse(text, track_buf, string);
	text_w[i] = ui_px_ceil(ui_text_width(text, scale));
}

static void parse_track(void)
{
	C2D_TextBufClear(track_buf);
	const sp_track *t = info.track;
	const char *name = t && t->name[0] ? t->name : tr(STR_UNTITLED);
	const char *artist = t && t->artist[0] ? t->artist
	                                       : tr(STR_UNKNOWN_ARTIST);
	parse_header(&title_text, 0, name, TXT_TITULO);
	parse_header(&artist_text, 1, artist, TXT_CUERPO);
	has_album = t && t->album[0];
	text_w[2] = 0;
	if (has_album)
		parse_header(&album_text, 2, t->album, TXT_CUERPO);
	parsed_ms = osGetTime();
}

static void parse_times(void)
{
	C2D_TextBufClear(time_buf);
	char text[16];
	player_format_time(info.elapsed_s, text, sizeof(text));
	parse(&elapsed_text, time_buf, text);
	player_format_time(info.duration_s, text, sizeof(text));
	parse(&duration_text, time_buf, text);
}

static void ensure_parsed(void)
{
	bool lang_changed = parsed_lang != lang_get();
	if (lang_changed) {
		C2D_TextBufClear(static_buf);
		parse(&finished_text, static_buf, tr(STR_PLAYER_FINISHED_TITLE));
	}
	if (lang_changed || parsed_serial != info.serial ||
	    parsed_track != info.track) {
		parse_track();
		parsed_serial = info.serial;
		parsed_track = info.track;
	}
	if (parsed_elapsed != info.elapsed_s ||
	    parsed_duration != info.duration_s) {
		parse_times();
		parsed_elapsed = info.elapsed_s;
		parsed_duration = info.duration_s;
	}
	parsed_lang = lang_get();
}

/* --- State ------------------------------------------------------------ */

/* The big cover shows nothing but the cover: no clock, no text. */
static now_look current_look(bool big)
{
	now_look look = { .big = big };
	if (big)
		return look;
	look.phase = info.phase;
	look.serial = info.serial;
	look.elapsed = info.elapsed_s;
	look.duration = info.duration_s;
	look.download = download.shown;
	look.lang = lang_get();
	unsigned ms = (unsigned)(osGetTime() - parsed_ms);
	for (int i = 0; i < HEADER_TEXTS; i++)
		look.rolls[i] = marquee_roll(ms, text_w[i], now_text_w());
	return look;
}

static bool same_look(const now_look *a, const now_look *b)
{
	for (int i = 0; i < HEADER_TEXTS; i++)
		if (a->rolls[i] != b->rolls[i])
			return false;
	return a->big == b->big && a->phase == b->phase && a->serial == b->serial &&
	       a->elapsed == b->elapsed && a->duration == b->duration &&
	       a->download == b->download && a->lang == b->lang;
}

bool top_now_dirty(bool big, const artwork_state *art)
{
	if (!drawn_valid || artwork_dirty(art))
		return true;
	now_look look = current_look(big);
	return !same_look(&look, &drawn);
}

/* --- Drawing ---------------------------------------------------------- */

static void draw_bar(const now_look *look, bool bar)
{
	int meta_h = ui_line_height(TXT_META);
	int cy = now_times_cy(bar, meta_h);
	bool finished = look->phase == PLAYER_PHASE_FINISHED;
	/* As the bottom player (7.5): "Track finished" instead of the
	 * times. */
	if (finished) {
		ui_text(&finished_text, SP_3, cy, TXT_META, COL_TEXTO_2);
	} else {
		ui_text(&elapsed_text, SP_3, cy, TXT_META, COL_TEXTO_2);
		int w = ui_px_ceil(ui_text_width(&duration_text, TXT_META));
		ui_text(&duration_text, SCREEN_TOP_W - SP_3 - w, cy, TXT_META,
		        COL_TEXTO_2);
	}
	ui_progress(now_progress_rect(bar, meta_h),
	            player_permille(look->download, 100),
	            player_progress_permille(finished, look->elapsed,
	                                     look->duration),
	            UI_HANDLE_REST);
}

/* `roll` < 0: a text that fits; otherwise how far it has rolled. */
static void header_text(const C2D_Text *text, int x, int cy, float scale,
                        u32 color, int roll)
{
	if (roll < 0)
		ui_text(text, x, cy, scale, color);
	else
		ui_text_marquee(text, x, cy, scale, color, now_text_w(), roll,
		                SCREEN_TOP_W);
}

void top_now_draw_header(artwork_state *art, bool centred, bool top,
                         int art_y, bool bar,
                         const C2D_Text *title, const C2D_Text *const *lines,
                         int count, const int *rolls, int icon,
                         const C2D_Text *const *meta, int meta_count)
{
	int title_h = ui_line_height(TXT_TITULO);
	int body_h = ui_line_height(TXT_CUERPO);
	int meta_h = ui_line_height(TXT_META);
	if (count > NOW_LINES)
		count = NOW_LINES;
	if (!meta || !centred)
		meta_count = 0;
	if (meta_count > ARTIST_BIO_LINES)
		meta_count = ARTIST_BIO_LINES;
	if (art_y < 0)
		art_y = now_detail_art_rect(bar).y;
	/* The bar only moves the detail card's cover, and the text with it. */
	if (centred)
		bar = false;
	/* The detail card's text is centred on the cover, or hangs from its
	 * top over the mini player (7.12). */
	int dy = !centred ? 0
	       : top ? now_detail_text_dy_top_at(art_y)
	       : now_detail_text_dy_meta_at(title_h, body_h, count, meta_h,
	                                    meta_count, art_y);
	if (centred)
		artwork_draw_or(art, now_detail_art_rect_at(art_y), ART_SHADOW_OFF,
		                icon);
	else
		artwork_draw_in(art, now_art_rect(bar), ART_SHADOW_OFF);
	int x = now_text_x();
	header_text(title, x, now_title_cy(bar, title_h) + dy, TXT_TITULO, COL_TEXTO,
	            rolls ? rolls[0] : -1);
	for (int i = 0; i < count; i++)
		header_text(lines[i], x, now_line_cy(bar, title_h, body_h, i) + dy,
		            TXT_CUERPO, COL_TEXTO_2, rolls ? rolls[1 + i] : -1);
	/* A paragraph, already wrapped to the column: it never rolls. */
	for (int i = 0; i < meta_count; i++)
		ui_text(meta[i], x,
		        now_detail_meta_cy(title_h, body_h, count, meta_h, i, dy),
		        TXT_META, COL_TEXTO_2);
}

void top_now_draw_card(artwork_state *art, bool bar)
{
	ensure_parsed();
	now_look look = current_look(false);

	const C2D_Text *lines[] = { &artist_text, &album_text };
	top_now_draw_header(art, false, false, -1, bar, &title_text, lines,
	                    has_album ? 2 : 1,
	                    look.rolls, ICON_NOTE, NULL, 0);
	draw_bar(&look, bar);

	drawn = look;
	drawn_valid = true;
}

void top_now_draw_big(artwork_state *art, bool bar)
{
	artwork_draw_in(art, now_big_art_rect(bar), ART_SHADOW_OFF);
	drawn = current_look(true);
	drawn_valid = true;
}
