#include "top_status.h"

#include "draw.h"
#include "icons.h"
#include "lang.h"
#include "status_layout.h"
#include "theme.h"
#include "ui_font.h"

#include <citro2d.h>

#include <stdio.h>

#define TEXT_GLYPHS 48

/* The console's group, right to left from x 388; the app's, left to right
 * from x 12. */
enum { R_BATTERY, R_CLOCK, R_WIFI, R_HEADSET, R_COUNT };
enum { L_SLEEP, L_DOWNLOADS, L_COUNT };

static const icon_id WIFI_ICON[] = {
	[STATUS_WIFI_OFF] = ICON_OFFLINE,
	[STATUS_WIFI_1] = ICON_WIFI_1,
	[STATUS_WIFI_2] = ICON_WIFI_2,
	[STATUS_WIFI_3] = ICON_WIFI_3,
};

static C2D_TextBuf text_buf;
static C2D_Text clock_text, pct_text, sleep_text, downloads_text;

static status_sample current, parsed, drawn;
static bool parsed_valid, drawn_valid;
/* The formats are the language's ("87 %", "87%"). */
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
	char text[24] = "";
	if (current.hour >= 0)
		snprintf(text, sizeof(text), "%02d:%02d", current.hour,
		         current.minute);
	parse(&clock_text, text);
	text[0] = '\0';
	int pct = status_battery_pct_shown(&current);
	if (pct >= 0)
		snprintf(text, sizeof(text), tr(STR_STATUS_BATTERY_FMT), pct);
	parse(&pct_text, text);
	text[0] = '\0';
	if (current.sleep > 0)
		snprintf(text, sizeof(text), tr(STR_STATUS_SLEEP_FMT), current.sleep);
	parse(&sleep_text, text);
	text[0] = '\0';
	if (current.downloads > 0)
		snprintf(text, sizeof(text), "%d", current.downloads);
	parse(&downloads_text, text);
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

/* An icon and its t_meta text e1 after it, if any. */
static void icon_text(icon_id id, int x, const C2D_Text *text, bool has_text)
{
	icon(id, x, COL_TEXTO);
	if (has_text)
		ui_text(text, x + ICON_S + STATUS_ICON_GAP, STATUS_CY, TXT_META,
		        COL_TEXTO_2);
}

/* The bolt, the battery with its fill and the percentage; the fill in
 * `clorofila` while the charger is in, as the progress bar fills. Low, all
 * of it in a flat chip with a `tinta` outline and `tinta` content (5.17's
 * segment), `ambar` or `coral`: never with the charger. */
static void draw_battery(int x, int w, status_battery cls, int pct_w)
{
	bool chip = cls == STATUS_BATTERY_LOW || cls == STATUS_BATTERY_CRITICAL;
	u32 ink = COL_TEXTO, pct_ink = COL_TEXTO_2;
	u32 fill_ink = current.adapter ? COL_CLOROFILA : COL_TEXTO;
	if (chip) {
		ui_rect r = { x, STATUS_CHIP_Y, w, STATUS_CHIP_H };
		ui_fill(r, COL_TINTA);
		ui_fill(ui_rect_inset(r, OUTLINE_W),
		        cls == STATUS_BATTERY_CRITICAL ? COL_CORAL : COL_AMBAR);
		ink = pct_ink = fill_ink = COL_TINTA;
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
		                   STATUS_BATTERY_FILL_H }, fill_ink);
	x += ICON_S;
	if (pct_w > 0)
		ui_text(&pct_text, x + STATUS_ICON_GAP, STATUS_CY, TXT_META, pct_ink);
}

/* The fan whole in `texto_off` (it reads on `capa`, 2.6), its lit arcs in
 * `texto` over it; with no connection, the fan struck through. */
static void draw_wifi(status_wifi wifi, int x)
{
	if (wifi == STATUS_WIFI_OFF) {
		icon(ICON_OFFLINE, x, COL_TEXTO);
		return;
	}
	if (wifi != STATUS_WIFI_3)
		icon(ICON_WIFI_3, x, COL_TEXTO_OFF);
	icon(WIFI_ICON[wifi], x, COL_TEXTO);
}

/* A panel with no relief (5.1) across the top: `capa`, and its `tinta`
 * edge at the foot, the side that meets the view. */
static void draw_band(void)
{
	ui_fill((ui_rect){ 0, 0, SCREEN_TOP_W, STATUS_LINE_Y }, COL_CAPA);
	ui_fill((ui_rect){ 0, STATUS_LINE_Y, SCREEN_TOP_W, OUTLINE_W },
	        COL_TINTA);
}

void top_status_draw(void)
{
	ensure_parsed();
	draw_band();

	/* The console's group. */
	int rw[R_COUNT] = { 0 }, rx[R_COUNT];
	status_battery cls = status_battery_class(&current);
	int pct_w = status_battery_pct_shown(&current) >= 0
	            ? text_w(&pct_text, TXT_META) : 0;
	if (cls != STATUS_BATTERY_NONE)
		rw[R_BATTERY] = status_battery_w(current.adapter, pct_w,
		                                 cls == STATUS_BATTERY_LOW ||
		                                 cls == STATUS_BATTERY_CRITICAL);
	if (current.hour >= 0)
		rw[R_CLOCK] = text_w(&clock_text, TXT_CUERPO);
	status_wifi wifi = status_wifi_icon(&current);
	if (wifi != STATUS_WIFI_NONE)
		rw[R_WIFI] = ICON_S;
	if (current.headset)
		rw[R_HEADSET] = ICON_S;
	int right_start = status_place_right(rw, R_COUNT, STATUS_RIGHT, rx);

	/* The app's: the moon alone at the end of the track. */
	int lw[L_COUNT] = { 0 }, lx[L_COUNT];
	int sleep_w = current.sleep > 0 ? text_w(&sleep_text, TXT_META) : 0;
	int dl_w = current.downloads > 0 ? text_w(&downloads_text, TXT_META) : 0;
	if (current.sleep >= STATUS_SLEEP_TRACK)
		lw[L_SLEEP] = status_icon_text_w(sleep_w);
	if (current.downloads > 0)
		lw[L_DOWNLOADS] = status_icon_text_w(dl_w);
	int left_end = status_place_left(lw, L_COUNT, STATUS_LEFT, lx);
	bool left_fits = status_groups_clear(left_end, right_start);

	if (rx[R_BATTERY] >= 0)
		draw_battery(rx[R_BATTERY], rw[R_BATTERY], cls, pct_w);
	if (rx[R_CLOCK] >= 0)
		ui_text(&clock_text, rx[R_CLOCK], STATUS_CY, TXT_CUERPO, COL_TEXTO);
	if (rx[R_WIFI] >= 0)
		draw_wifi(wifi, rx[R_WIFI]);
	if (rx[R_HEADSET] >= 0)
		icon(ICON_HEADPHONES, rx[R_HEADSET], COL_TEXTO);
	if (left_fits && lx[L_SLEEP] >= 0)
		icon_text(ICON_SLEEP, lx[L_SLEEP], &sleep_text, sleep_w > 0);
	if (left_fits && lx[L_DOWNLOADS] >= 0)
		icon_text(ICON_DOWNLOAD, lx[L_DOWNLOADS], &downloads_text, dl_w > 0);

	drawn = current;
	drawn_lang = lang_get();
	drawn_valid = true;
}
