/* Layout of the top screen while a page of Settings shows (top_settings.h,
 * docs/STYLES.md 7.8): where you are, and what the focused row does. Pure
 * C with no 3DS headers, tested in tests/native_logic_test.c. Whole
 * pixels throughout.
 *
 * Top screen, 400 x 240, the same panel as the downloads manager's card
 * (downloads_view_logic.h), e4 from the edges:
 *   panel        16..224, or 16..176 over the mini player (184..224)
 *   title        32..56   the page's name, t_titulo
 *   rule         64       1 px `capa_luz` across the text column
 *   label        73..93   the focused row, t_cabeza
 *   value        93..111  its value, t_cuerpo `clorofila`, if it has one
 *   description  115..    t_cuerpo lines of 15 px, wrapped: four, or three
 *                         over the mini player (115..160)
 * Every text is anchored to the top: none moves when the mini player
 * comes or goes; the description loses a line. */
#ifndef SETTINGS_TOP_LAYOUT_H
#define SETTINGS_TOP_LAYOUT_H

#include "layout.h"
#include "now_layout.h"
#include "theme.h"

#include <stdbool.h>

#define SETTINGS_TOP_TITLE_H 24
#define SETTINGS_TOP_LABEL_H 20
#define SETTINGS_TOP_VALUE_H 18
/* A t_cuerpo line (ui_line_height(TXT_CUERPO) with the system font). */
#define SETTINGS_TOP_LINE_H 15
#define SETTINGS_TOP_DESC_LINES 4
#define SETTINGS_TOP_DESC_LINES_MINI 3

/* SP_2 clear of the mini player when it shows. */
static inline ui_rect settings_top_panel_rect(bool mini)
{
	int bottom = mini ? now_mini_clear_bottom(now_mini_panel_rect())
	                  : SCREEN_H - SP_4;
	ui_rect r = { SP_4, SP_4, SCREEN_TOP_W - 2 * SP_4, bottom - SP_4 };
	return r;
}

/* The text column, SP_4 inside the panel. */
static inline int settings_top_text_x(void)
{
	return settings_top_panel_rect(false).x + SP_4;
}

static inline int settings_top_text_w(void)
{
	return settings_top_panel_rect(false).w - 2 * SP_4;
}

static inline int settings_top_title_cy(void)
{
	return settings_top_panel_rect(false).y + SP_4 + SETTINGS_TOP_TITLE_H / 2;
}

static inline ui_rect settings_top_rule_rect(void)
{
	ui_rect r = { settings_top_text_x(),
	              settings_top_title_cy() + SETTINGS_TOP_TITLE_H / 2 + SP_2,
	              settings_top_text_w(), OUTLINE_W };
	return r;
}

static inline int settings_top_label_cy(void)
{
	ui_rect rule = settings_top_rule_rect();
	return rule.y + rule.h + SP_2 + SETTINGS_TOP_LABEL_H / 2;
}

static inline int settings_top_value_cy(void)
{
	return settings_top_label_cy() + SETTINGS_TOP_LABEL_H / 2 +
	       SETTINGS_TOP_VALUE_H / 2;
}

/* The top of the description's first line: under the value, or under the
 * label for a row with none. */
static inline int settings_top_desc_y(bool value)
{
	int above = value ? settings_top_value_cy() + SETTINGS_TOP_VALUE_H / 2
	                  : settings_top_label_cy() + SETTINGS_TOP_LABEL_H / 2;
	return above + SP_1;
}

/* The centre of description line `i`. */
static inline int settings_top_desc_cy(bool value, int i)
{
	return settings_top_desc_y(value) + i * SETTINGS_TOP_LINE_H +
	       SETTINGS_TOP_LINE_H / 2;
}

/* How many lines the description may take: what is drawn ends SP_4 above
 * the panel's bottom, at most four (three over the mini player). The
 * texts are written to fit three. */
static inline int settings_top_desc_lines(bool mini, bool value)
{
	ui_rect panel = settings_top_panel_rect(mini);
	int room = (panel.y + panel.h - SP_4 - settings_top_desc_y(value)) /
	           SETTINGS_TOP_LINE_H;
	int max = mini ? SETTINGS_TOP_DESC_LINES_MINI : SETTINGS_TOP_DESC_LINES;
	return room < 0 ? 0 : room > max ? max : room;
}

#endif
