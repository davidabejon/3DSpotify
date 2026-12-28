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
 * comes or goes; the description loses a line.
 *
 * With the status bar (`bar`, status_layout.h) the panel starts at 36, as
 * far under the bar as its bottom is above the screen's (16); inside it,
 * SP_3 over the title and SP_1 either side of the rule: the title is 16 px
 * lower (60), the rule 12 (76), the rest 8 (label 91, value 110,
 * description 123..). The description ends SP_2 above the panel's bottom
 * instead of SP_4, so it keeps its four lines (three over the mini
 * player). */
#ifndef SETTINGS_TOP_LAYOUT_H
#define SETTINGS_TOP_LAYOUT_H

#include "layout.h"
#include "now_layout.h"
#include "status_layout.h"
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
static inline ui_rect settings_top_panel_rect(bool mini, bool bar)
{
	int bottom = mini ? now_mini_clear_bottom(now_mini_panel_rect())
	                  : SCREEN_H - SP_4;
	int top = top_page_y(bar);
	ui_rect r = { SP_4, top, SCREEN_TOP_W - 2 * SP_4, bottom - top };
	return r;
}

/* The text column, SP_4 inside the panel. */
static inline int settings_top_text_x(void)
{
	return settings_top_panel_rect(false, false).x + SP_4;
}

static inline int settings_top_text_w(void)
{
	return settings_top_panel_rect(false, false).w - 2 * SP_4;
}

static inline int settings_top_title_cy(bool bar)
{
	return settings_top_panel_rect(false, bar).y + top_page_pad(bar) +
	       SETTINGS_TOP_TITLE_H / 2;
}

/* Over and under the rule. */
static inline int settings_top_rule_gap(bool bar)
{
	return bar ? SP_1 : SP_2;
}

static inline ui_rect settings_top_rule_rect(bool bar)
{
	ui_rect r = { settings_top_text_x(),
	              settings_top_title_cy(bar) + SETTINGS_TOP_TITLE_H / 2 +
	              settings_top_rule_gap(bar),
	              settings_top_text_w(), OUTLINE_W };
	return r;
}

static inline int settings_top_label_cy(bool bar)
{
	ui_rect rule = settings_top_rule_rect(bar);
	return rule.y + rule.h + settings_top_rule_gap(bar) +
	       SETTINGS_TOP_LABEL_H / 2;
}

static inline int settings_top_value_cy(bool bar)
{
	return settings_top_label_cy(bar) + SETTINGS_TOP_LABEL_H / 2 +
	       SETTINGS_TOP_VALUE_H / 2;
}

/* The top of the description's first line: under the value, or under the
 * label for a row with none. */
static inline int settings_top_desc_y(bool bar, bool value)
{
	int above = value ? settings_top_value_cy(bar) + SETTINGS_TOP_VALUE_H / 2
	                  : settings_top_label_cy(bar) + SETTINGS_TOP_LABEL_H / 2;
	return above + SP_1;
}

/* The centre of description line `i`. */
static inline int settings_top_desc_cy(bool bar, bool value, int i)
{
	return settings_top_desc_y(bar, value) + i * SETTINGS_TOP_LINE_H +
	       SETTINGS_TOP_LINE_H / 2;
}

/* How many lines the description may take: what is drawn ends SP_4 above
 * the panel's bottom (SP_2 with the status bar), at most four (three over
 * the mini player). The texts are written to fit three. */
static inline int settings_top_desc_lines(bool mini, bool bar, bool value)
{
	ui_rect panel = settings_top_panel_rect(mini, bar);
	int room = (panel.y + panel.h - top_panel_pad_bottom(bar) -
	            settings_top_desc_y(bar, value)) / SETTINGS_TOP_LINE_H;
	int max = mini ? SETTINGS_TOP_DESC_LINES_MINI : SETTINGS_TOP_DESC_LINES;
	return room < 0 ? 0 : room > max ? max : room;
}

/* The Updates page (top_update.h) fills the panel with its text instead:
 * every whole line that fits under the value, the same margins. */
static inline int settings_top_body_lines(bool mini, bool bar)
{
	ui_rect panel = settings_top_panel_rect(mini, bar);
	int room = (panel.y + panel.h - top_panel_pad_bottom(bar) -
	            settings_top_desc_y(bar, true)) / SETTINGS_TOP_LINE_H;
	return room < 0 ? 0 : room;
}

/* Its scroll indicator (5.11), SP_1 wide at the text column's right, as
 * tall as the lines shown; the text leaves SP_2 beside it. */
#define SETTINGS_TOP_SCROLL_W SP_1

static inline ui_rect settings_top_scroll_track(bool mini, bool bar)
{
	int lines = settings_top_body_lines(mini, bar);
	ui_rect r = { settings_top_text_x() + settings_top_text_w() -
	              SETTINGS_TOP_SCROLL_W,
	              settings_top_desc_y(bar, true), SETTINGS_TOP_SCROLL_W,
	              lines * SETTINGS_TOP_LINE_H };
	return r;
}

static inline int settings_top_body_w(void)
{
	return settings_top_text_w() - SETTINGS_TOP_SCROLL_W - SP_2;
}

/* The release's notes being read take the whole screen, where an artist's
 * biography goes (7.12): no panel and no mini player. */
static inline ui_rect update_page_rect(bool bar)
{
	int top = top_card_y(bar);
	ui_rect r = { SP_3, top,
	              SCREEN_TOP_W - 2 * SP_3 - SP_2 - SETTINGS_TOP_SCROLL_W,
	              SCREEN_H - SP_3 - top };
	return r;
}

static inline int update_page_lines(bool bar)
{
	return update_page_rect(bar).h / SETTINGS_TOP_LINE_H;
}

#endif
