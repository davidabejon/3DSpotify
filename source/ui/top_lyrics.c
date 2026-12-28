#include "top_lyrics.h"

#include "draw.h"
#include "lyrics_layout.h"
#include "text_wrap.h"
#include "theme.h"
#include "ui_font.h"

#include <citro2d.h>

/* A full column of rows, and the longest line measured. */
#define PAGE_GLYPHS 2048
#define MEASURE_GLYPHS (TEXT_WRAP_LINE_MAX + 4)

static C2D_TextBuf page_buf, measure_buf;
static C2D_Text texts[LYRICS_ROWS_VISIBLE_MAX];
static struct {
	int row;
	bool current;
} rows[LYRICS_ROWS_VISIBLE_MAX];
static int row_count;
/* A plain page's furthest scroll, measured once per page: drawing happens
 * far more often than it changes. */
static int page_max;

static const lyrics_doc *doc;
static unsigned serial;
static int current = -1;
static int scroll;
static bool bar;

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

static int wrap(int line, char (*out)[TEXT_WRAP_LINE_MAX])
{
	return text_wrap(doc->lines[line].text, (float)lyrics_area(bar).w,
	                 LYRICS_LINE_ROWS_MAX, measure, NULL, out);
}

/* A line with no words, an instrumental gap, still takes its row. */
static int rows_of(int line, void *ctx)
{
	(void)ctx;
	static char wrapped[LYRICS_LINE_ROWS_MAX][TEXT_WRAP_LINE_MAX];
	int n = wrap(line, wrapped);
	return n > 0 ? n : 1;
}

static int visible_rows(void)
{
	return lyrics_visible_rows(bar, ui_line_height(TXT_CUERPO));
}

static int max_scroll(void)
{
	return lyrics_max_scroll(doc->count, visible_rows(), rows_of, NULL);
}

void top_lyrics_set(const lyrics_doc *next, unsigned next_serial,
                    uint32_t position_ms, bool next_bar)
{
	if (next != doc || next_serial != serial) {
		doc = next;
		serial = next_serial;
		scroll = 0;
		current = -1;
		parsed = drawn_valid = false;
	}
	if (next_bar != bar) {
		bar = next_bar;
		parsed = drawn_valid = false;
	}
	int at = doc ? lyrics_index_at(doc, position_ms) : -1;
	if (at != current) {
		current = at;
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
	return !drawn_valid;
}

static void parse_page(void)
{
	static char wrapped[LYRICS_LINE_ROWS_MAX][TEXT_WRAP_LINE_MAX];
	lyrics_placed placed[LYRICS_ROWS_VISIBLE_MAX];
	int visible = visible_rows();
	int n = doc->synced
	        ? lyrics_place_synced(doc->count, current, visible, rows_of,
	                              NULL, placed)
	        : lyrics_place_page(doc->count, scroll, visible, rows_of, NULL,
	                            placed);
	C2D_TextBufClear(page_buf);
	row_count = 0;
	for (int i = 0; i < n; i++) {
		int lines = wrap(placed[i].line, wrapped);
		for (int k = 0; k < lines && row_count < LYRICS_ROWS_VISIBLE_MAX;
		     k++) {
			ui_parse(&texts[row_count], page_buf, wrapped[k]);
			C2D_TextOptimize(&texts[row_count]);
			rows[row_count].row = placed[i].row + k;
			/* Plain lyrics have no current line: all read the same. */
			rows[row_count].current = !doc->synced ||
			                          placed[i].line == current;
			row_count++;
		}
	}
	page_max = doc->synced ? 0 : max_scroll();
	parsed = true;
}

void top_lyrics_draw(void)
{
	if (!doc)
		return;
	if (!parsed)
		parse_page();
	ui_rect area = lyrics_area(bar);
	int row_h = ui_line_height(TXT_CUERPO);
	for (int i = 0; i < row_count; i++)
		ui_text_centered(&texts[i], SCREEN_TOP_W / 2,
		                 area.y + rows[i].row * row_h + row_h / 2,
		                 TXT_CUERPO,
		                 rows[i].current ? COL_TEXTO : COL_TEXTO_2);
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
