#include "top_lyrics.h"

#include "draw.h"
#include "lyrics_layout.h"
#include "text_wrap.h"
#include "theme.h"
#include "ui_font.h"

#include <3ds.h>
#include <citro2d.h>

#include <math.h>
#include <string.h>

/* Every row of the verses on screen, before and after a slide, and the
 * longest line measured. */
#define PAGE_ROWS 40
#define PAGE_GLYPHS 4096
#define MEASURE_GLYPHS (TEXT_WRAP_LINE_MAX + 4)

/* The verse being sung: larger, in the accent (2.6). */
#define CURRENT_SCALE TXT_TITULO
#define CURRENT_INK COL_LIMA

static C2D_TextBuf page_buf, measure_buf;
static C2D_Text texts[PAGE_ROWS];
/* One row of a verse, where it comes from and where it goes: `y` from the
 * column's top, `big` 0 to 1 towards the current verse's look, `seen`
 * whether that end of the slide shows it. */
static struct {
	float y_from, y_to;
	float big_from, big_to;
	bool seen_from, seen_to;
	int k;                  /* which of its verse's rows */
} rows[PAGE_ROWS];
static int row_count;
/* A plain page's furthest scroll, measured once per page: drawing happens
 * far more often than it changes. */
static int page_max;

static const lyrics_doc *doc;
static unsigned serial;
static int current = -1;
/* The verse the slide leaves, and when it started. */
static int previous = -1;
static u64 moved_ms;
static bool moving;
static int scroll;
static bool bar;
/* Each verse's rows, 0 until measured: measuring is the costly part. */
static u8 row_cache[LYRICS_MAX_LINES];

/* What is parsed, and what was drawn. */
static bool parsed;
static bool drawn_valid;

bool top_lyrics_init(void)
{
	page_buf = C2D_TextBufNew(PAGE_GLYPHS);
	measure_buf = C2D_TextBufNew(MEASURE_GLYPHS);
	if (!page_buf || !measure_buf) {
		top_lyrics_exit();
		return false;
	}
	return true;
}

void top_lyrics_exit(void)
{
	if (page_buf)
		C2D_TextBufDelete(page_buf);
	if (measure_buf)
		C2D_TextBufDelete(measure_buf);
	page_buf = measure_buf = NULL;
	doc = NULL;
}

static float measure(const char *string, void *ctx)
{
	(void)ctx;
	return ui_measure(measure_buf, string, TXT_CUERPO);
}

/* Synced verses wrap for the current verse's size, the larger. */
static int wrap(int line, char (*out)[TEXT_WRAP_LINE_MAX])
{
	float width = (float)lyrics_area(bar).w;
	if (doc->synced)
		width = width * TXT_CUERPO / CURRENT_SCALE;
	return text_wrap(doc->lines[line].text, width, LYRICS_LINE_ROWS_MAX,
	                 measure, NULL, out);
}

/* A line with no words, an instrumental gap, still takes its row. */
static int rows_of(int line, void *ctx)
{
	(void)ctx;
	static char wrapped[LYRICS_LINE_ROWS_MAX][TEXT_WRAP_LINE_MAX];
	if (!row_cache[line]) {
		int n = wrap(line, wrapped);
		row_cache[line] = (u8)(n > 0 ? n : 1);
	}
	return row_cache[line];
}

static lyrics_metrics metrics(void)
{
	lyrics_metrics m = { ui_line_height(TXT_CUERPO),
	                     ui_line_height(CURRENT_SCALE), SP_1,
	                     lyrics_area(bar).h };
	return m;
}

static int visible_rows(void)
{
	return lyrics_visible_rows(bar, ui_line_height(TXT_CUERPO));
}

static int max_scroll(void)
{
	return lyrics_max_scroll(doc->count, visible_rows(), rows_of, NULL);
}

/* The document or the column changed: all measured and placed again, with
 * no slide. */
static void reset(void)
{
	memset(row_cache, 0, sizeof(row_cache));
	previous = current;
	moving = false;
	parsed = drawn_valid = false;
}

void top_lyrics_set(const lyrics_doc *next, unsigned next_serial,
                    uint32_t position_ms, bool next_bar)
{
	bool other = next != doc || next_serial != serial;
	bool resized = next_bar != bar;
	doc = next;
	serial = next_serial;
	bar = next_bar;
	int at = doc ? lyrics_index_at(doc, position_ms) : -1;
	if (other || resized) {
		if (other)
			scroll = 0;
		current = at;
		reset();
		return;
	}
	if (at != current) {
		int jump = at > current ? at - current : current - at;
		previous = jump > LYRICS_ANIM_MAX_JUMP ? at : current;
		current = at;
		moving = previous != current;
		moved_ms = osGetTime();
		parsed = drawn_valid = false;
	}
}

void top_lyrics_scroll(int lines)
{
	if (!doc || doc->synced)
		return;
	int max = max_scroll();
	int next = scroll + lines;
	next = next > max ? max : next;
	next = next < 0 ? 0 : next;
	if (next != scroll) {
		scroll = next;
		parsed = drawn_valid = false;
	}
}

bool top_lyrics_dirty(void)
{
	/* 9: every frame only while a change of verse slides. */
	return !drawn_valid || moving;
}

/* Parses one verse's rows; returns them, fewer when the page is full. */
static int parse_line(int line)
{
	static char wrapped[LYRICS_LINE_ROWS_MAX][TEXT_WRAP_LINE_MAX];
	int lines = wrap(line, wrapped);
	int k = 0;
	for (; k < lines && row_count + k < PAGE_ROWS; k++) {
		ui_parse(&texts[row_count + k], page_buf, wrapped[k]);
		C2D_TextOptimize(&texts[row_count + k]);
		rows[row_count + k].k = k;
	}
	return k;
}

/* The verses shown before or after the slide, each with both its places. */
static void parse_synced(void)
{
	lyrics_metrics m = metrics();
	int first, last, old_first, old_last;
	if (!lyrics_stack_range(doc->count, current, rows_of, NULL, &m, &first,
	                        &last))
		return;
	/* With lyrics to show, both have a range. */
	if (!lyrics_stack_range(doc->count, previous, rows_of, NULL, &m,
	                        &old_first, &old_last))
		return;
	int lo = old_first < first ? old_first : first;
	int hi = old_last > last ? old_last : last;
	for (int line = lo; line <= hi; line++) {
		float from = (float)lyrics_stack_y(doc->count, previous, line,
		                                   rows_of, NULL, &m);
		float to = (float)lyrics_stack_y(doc->count, current, line,
		                                 rows_of, NULL, &m);
		int n = parse_line(line);
		for (int k = 0; k < n; k++) {
			int h_from = line == previous ? m.big_h : m.row_h;
			int h_to = line == current ? m.big_h : m.row_h;
			rows[row_count].y_from = from + k * h_from;
			rows[row_count].y_to = to + k * h_to;
			rows[row_count].big_from = line == previous;
			rows[row_count].big_to = line == current;
			rows[row_count].seen_from =
				line >= old_first && line <= old_last;
			rows[row_count].seen_to = line >= first && line <= last;
			row_count++;
		}
	}
}

/* Plain lyrics have no current verse: the page, all alike. */
static void parse_plain_page(void)
{
	lyrics_placed placed[LYRICS_ROWS_VISIBLE_MAX];
	int n = lyrics_place_page(doc->count, scroll, visible_rows(), rows_of,
	                          NULL, placed);
	int row_h = ui_line_height(TXT_CUERPO);
	for (int i = 0; i < n; i++) {
		int lines = parse_line(placed[i].line);
		for (int k = 0; k < lines; k++) {
			float y = (float)((placed[i].row + k) * row_h);
			rows[row_count].y_from = rows[row_count].y_to = y;
			rows[row_count].big_from = rows[row_count].big_to = 0.0f;
			rows[row_count].seen_from = rows[row_count].seen_to = true;
			row_count++;
		}
	}
}

static void parse_page(void)
{
	C2D_TextBufClear(page_buf);
	row_count = 0;
	if (doc->synced)
		parse_synced();
	else
		parse_plain_page();
	page_max = doc->synced ? 0 : max_scroll();
	parsed = true;
}

/* Each channel `t` of the way from one colour to the other, at `alpha`. */
static u32 blend(u32 from, u32 to, float t, float alpha)
{
	u32 out = 0;
	for (int shift = 0; shift < 32; shift += 8) {
		float v = lyrics_mix((float)((from >> shift) & 0xFF),
		                     (float)((to >> shift) & 0xFF), t);
		if (shift == 24)
			v *= alpha;
		out |= (u32)lroundf(v) << shift;
	}
	return out;
}

void top_lyrics_draw(void)
{
	if (!doc)
		return;
	if (!parsed)
		parse_page();
	float t = moving ? lyrics_ease((unsigned)(osGetTime() - moved_ms))
	                 : 1.0f;
	ui_rect area = lyrics_area(bar);
	/* Plain lyrics read in the bright ink. */
	u32 rest = doc->synced ? COL_TEXTO_2 : COL_TEXTO;
	for (int i = 0; i < row_count; i++) {
		/* A verse coming in or going out fades. */
		float alpha = lyrics_mix(rows[i].seen_from, rows[i].seen_to, t);
		if (alpha <= 0.0f)
			continue;
		float big = lyrics_mix(rows[i].big_from, rows[i].big_to, t);
		float scale = lyrics_mix(TXT_CUERPO, CURRENT_SCALE, big);
		float h = lyrics_mix(ui_line_height(TXT_CUERPO),
		                     ui_line_height(CURRENT_SCALE), big);
		float y = lyrics_mix(rows[i].y_from, rows[i].y_to, t);
		ui_text_centered(&texts[i], SCREEN_TOP_W / 2,
		                 area.y + (int)lroundf(y + h / 2), scale,
		                 blend(rest, CURRENT_INK, big, alpha));
	}
	if (t >= 1.0f)
		moving = false;
	/* 5.11: only for a page that does not fit. */
	int max = page_max;
	if (max > 0) {
		ui_rect track = { SCREEN_TOP_W - SP_2 - LYRICS_SCROLL_W, area.y,
		                  LYRICS_SCROLL_W, area.h };
		int thumb_h = area.h * visible_rows() / (doc->count > 0
		                                         ? doc->count : 1);
		thumb_h = thumb_h < SP_3 ? SP_3
		        : thumb_h > area.h / 2 ? area.h / 2 : thumb_h;
		int thumb_y = area.y + (area.h - thumb_h) * scroll / max;
		ui_fill(track, COL_CAPA);
		ui_fill((ui_rect){ track.x, thumb_y, track.w, thumb_h },
		        COL_CLOROFILA);
	}
	drawn_valid = true;
}
