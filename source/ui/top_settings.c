#include "top_settings.h"

#include "draw.h"
#include "lang.h"
#include "settings_top_layout.h"
#include "text_wrap.h"
#include "theme.h"
#include "ui_font.h"
#include "view_settings.h"

#include <citro2d.h>

#include <string.h>

#define TEXT_GLYPHS 768
/* Room for measuring a description's line. */
#define MEASURE_GLYPHS TEXT_WRAP_LINE_MAX

static C2D_TextBuf text_buf, measure_buf;
static C2D_Text title_text, label_text, value_text;
static C2D_Text desc_text[SETTINGS_TOP_DESC_LINES];
static int desc_count;

static settings_top_info parsed;
static bool parsed_valid, parsed_mini, parsed_bar;
static lang_id parsed_lang = LANG_COUNT;

static settings_top_info drawn;
static bool drawn_valid;
static lang_id drawn_lang = LANG_COUNT;

bool top_settings_init(void)
{
	text_buf = C2D_TextBufNew(TEXT_GLYPHS);
	measure_buf = C2D_TextBufNew(MEASURE_GLYPHS);
	return text_buf != NULL && measure_buf != NULL;
}

void top_settings_exit(void)
{
	if (text_buf)
		C2D_TextBufDelete(text_buf);
	if (measure_buf)
		C2D_TextBufDelete(measure_buf);
	text_buf = measure_buf = NULL;
	parsed_valid = drawn_valid = false;
}

static float measure_body(const char *string, void *ctx)
{
	(void)ctx;
	return ui_measure(measure_buf, string, TXT_CUERPO);
}

static void parse(const settings_top_info *info, bool mini, bool bar)
{
	int w = settings_top_text_w();
	C2D_TextBufClear(text_buf);
	ui_parse_fitted(&title_text, text_buf, measure_buf,
	                info->title < STR_COUNT ? tr(info->title) : "",
	                TXT_TITULO, w);
	ui_parse_fitted(&label_text, text_buf, measure_buf, info->label,
	                TXT_CABEZA, w);
	ui_parse_fitted(&value_text, text_buf, measure_buf, info->value,
	                TXT_CUERPO, w);
	desc_count = 0;
	if (info->desc < STR_COUNT) {
		/* Written to fit three lines; one that does not ends in "...". */
		static char lines[SETTINGS_TOP_DESC_LINES][TEXT_WRAP_LINE_MAX];
		desc_count = text_wrap(tr(info->desc), (float)w,
		                       settings_top_desc_lines(mini, bar,
		                                               info->value[0] != 0),
		                       measure_body, NULL, lines);
		for (int i = 0; i < desc_count; i++) {
			ui_parse(&desc_text[i], text_buf, lines[i]);
			C2D_TextOptimize(&desc_text[i]);
		}
	}
	parsed = *info;
	parsed_valid = true;
	parsed_mini = mini;
	parsed_bar = bar;
	parsed_lang = lang_get();
}

bool top_settings_dirty(void)
{
	settings_top_info now;
	view_settings_top_info(&now);
	return !drawn_valid || drawn_lang != lang_get() ||
	       memcmp(&now, &drawn, sizeof(now)) != 0;
}

void top_settings_draw(bool mini, bool bar)
{
	settings_top_info info;
	view_settings_top_info(&info);
	if (!parsed_valid || parsed_mini != mini ||
	    parsed_bar != bar || parsed_lang != lang_get() ||
	    memcmp(&info, &parsed, sizeof(info)) != 0)
		parse(&info, mini, bar);

	ui_rect panel = settings_top_panel_rect(mini, bar);
	ui_panel(panel);
	int x = settings_top_text_x();
	ui_text(&title_text, x, settings_top_title_cy(bar), TXT_TITULO, COL_TEXTO);
	ui_fill(settings_top_rule_rect(bar), COL_CAPA_LUZ);
	bool value = info.value[0] != 0;
	if (info.label[0])
		ui_text(&label_text, x, settings_top_label_cy(bar), TXT_CABEZA,
		        COL_TEXTO);
	if (value)
		ui_text(&value_text, x, settings_top_value_cy(bar), TXT_CUERPO,
		        COL_CLOROFILA);
	for (int i = 0; i < desc_count; i++)
		ui_text(&desc_text[i], x, settings_top_desc_cy(bar, value, i), TXT_CUERPO,
		        COL_TEXTO_2);

	drawn = info;
	drawn_valid = true;
	drawn_lang = lang_get();
}
