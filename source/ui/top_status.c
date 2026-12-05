#include "top_status.h"

#include "draw.h"
#include "icons.h"
#include "lang.h"
#include "status_layout.h"
#include "theme.h"
#include "ui_font.h"

#include <citro2d.h>

#include <stdio.h>

#define TEXT_GLYPHS 32

/* The console's group, right to left from x 388. */
enum { R_BATTERY, R_CLOCK, R_WIFI, R_COUNT };

static const icon_id WIFI_ICON[] = {
	[STATUS_WIFI_OFF] = ICON_OFFLINE,
	[STATUS_WIFI_1] = ICON_WIFI_1,
	[STATUS_WIFI_2] = ICON_WIFI_2,
	[STATUS_WIFI_3] = ICON_WIFI_3,
};

static C2D_TextBuf text_buf;
static C2D_Text clock_text, pct_text;

static status_sample current, parsed, drawn;
static bool parsed_valid, drawn_valid;
/* The percentage's format is the language's ("87 %", "87%"). */
static lang_id parsed_lang = LANG_COUNT, drawn_lang = LANG_COUNT;

bool top_status_init(void)
{
	text_buf = C2D_TextBufNew(TEXT_GLYPHS);
	current = parsed = drawn = status_sample_none();
	parsed_valid = drawn_valid = false;
	return text_buf != NULL;
}

void top_status_exit(void)
{
	if (text_buf)
		C2D_TextBufDelete(text_buf);
	text_buf = NULL;
	parsed_valid = drawn_valid = false;
}

void top_status_set(const status_sample *s)
{
	current = *s;
}

bool top_status_dirty(void)
{
	return !drawn_valid || drawn_lang != lang_get() ||
	       !status_same(&current, &drawn);
}

void top_status_invalidate(void)
{
	drawn_valid = false;
}

static void parse(C2D_Text *text, const char *string)
{
	ui_parse(text, text_buf, string);
	C2D_TextOptimize(text);
}

/* The texts, only when what they say changed. */
static void ensure_parsed(void)
{
	if (parsed_valid && parsed_lang == lang_get() &&
	    status_same(&current, &parsed))
		return;
	C2D_TextBufClear(text_buf);
	char text[16] = "";
	if (current.hour >= 0)
		snprintf(text, sizeof(text), "%02d:%02d", current.hour,
		         current.minute);
	parse(&clock_text, text);
	text[0] = '\0';
	int pct = status_battery_pct_shown(&current);
	if (pct >= 0)
		snprintf(text, sizeof(text), tr(STR_STATUS_BATTERY_FMT), pct);
	parse(&pct_text, text);
	parsed = current;
	parsed_lang = lang_get();
	parsed_valid = true;
}

static int text_w(const C2D_Text *text, float scale)
{
	return ui_px_ceil(ui_text_width(text, scale));
}

static void icon(icon_id id, int x, u32 ink)
{
	C2D_Image img = icon_image(id);
	ui_icon(&img, x, STATUS_ICON_Y, ink);
}

/* The bolt, the battery with its fill and the percentage; low, all of it
 * in a flat chip with a `tinta` outline and `tinta` content (5.17's
 * segment), `ambar` or `coral`. */
static void draw_battery(int x, int w, status_battery cls, int pct_w)
{
	bool chip = cls == STATUS_BATTERY_LOW || cls == STATUS_BATTERY_CRITICAL;
	u32 ink = COL_TEXTO, pct_ink = COL_TEXTO_2;
	if (chip) {
		ui_rect r = { x, STATUS_CHIP_Y, w, STATUS_CHIP_H };
		ui_fill(r, COL_TINTA);
		ui_fill(ui_rect_inset(r, OUTLINE_W),
		        cls == STATUS_BATTERY_CRITICAL ? COL_CORAL : COL_AMBAR);
		ink = pct_ink = COL_TINTA;
		x += STATUS_CHIP_PAD;
	}
	if (current.adapter) {
		icon(ICON_CHARGING, x, ink);
		x += ICON_S + STATUS_ICON_GAP;
	}
	icon(ICON_BATTERY, x, ink);
	int fill = status_battery_fill(&current);
	if (fill > 0)
		ui_fill((ui_rect){ x + STATUS_BATTERY_FILL_X,
		                   STATUS_ICON_Y + STATUS_BATTERY_FILL_Y, fill,
		                   STATUS_BATTERY_FILL_H }, ink);
	x += ICON_S;
	if (pct_w > 0)
		ui_text(&pct_text, x + STATUS_ICON_GAP, STATUS_CY, TXT_META, pct_ink);
}

void top_status_draw(void)
{
	ensure_parsed();
	int w[R_COUNT] = { 0 }, x[R_COUNT];
	status_battery cls = status_battery_class(&current);
	int pct_w = status_battery_pct_shown(&current) >= 0
	            ? text_w(&pct_text, TXT_META) : 0;
	if (cls != STATUS_BATTERY_NONE)
		w[R_BATTERY] = status_battery_w(current.adapter, pct_w,
		                                cls == STATUS_BATTERY_LOW ||
		                                cls == STATUS_BATTERY_CRITICAL);
	if (current.hour >= 0)
		w[R_CLOCK] = text_w(&clock_text, TXT_CUERPO);
	status_wifi wifi = status_wifi_icon(&current);
	if (wifi != STATUS_WIFI_NONE)
		w[R_WIFI] = ICON_S;
	status_place_right(w, R_COUNT, STATUS_RIGHT, x);
	if (x[R_WIFI] >= 0)
		icon(WIFI_ICON[wifi], x[R_WIFI], COL_TEXTO);
	if (x[R_BATTERY] >= 0)
		draw_battery(x[R_BATTERY], w[R_BATTERY], cls, pct_w);
	if (x[R_CLOCK] >= 0)
		ui_text(&clock_text, x[R_CLOCK], STATUS_CY, TXT_CUERPO, COL_TEXTO);
	drawn = current;
	drawn_lang = lang_get();
	drawn_valid = true;
}
