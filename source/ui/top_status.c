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

/* Left to right from x 12: the clock, the Wi-Fi, the headphones. Centred:
 * the sleep timer, the downloads. The battery alone on the right. */
enum { L_CLOCK, L_WIFI, L_HEADSET, L_COUNT };
enum { C_SLEEP, C_DOWNLOADS, C_COUNT };

static const icon_id WIFI_ICON[] = {
	[STATUS_WIFI_OFF] = ICON_BAR_OFFLINE,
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

/* An icon and its t_meta text e1 after it, if any; both in `texto`, as
 * the clock. */
static void icon_text(icon_id id, int x, const C2D_Text *text, bool has_text)
{
	icon(id, x, COL_TEXTO);
	if (has_text)
		ui_text(text, x + ICON_S + STATUS_ICON_GAP, STATUS_CY, TXT_META,
		        COL_TEXTO);
}

/* The bolt, the battery with its fill and the percentage; the fill in
 * `clorofila` while the charger is in, as the progress bar fills. Low, all
 * of it in a flat chip with a `tinta` outline and `tinta` content (5.17's
 * segment), `ambar` or `coral`: never with the charger. */
static void draw_battery(int x, int w, status_battery cls, int pct_w)
{
	bool chip = cls == STATUS_BATTERY_LOW || cls == STATUS_BATTERY_CRITICAL;
	u32 ink = COL_TEXTO, pct_ink = COL_TEXTO;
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
		icon(ICON_CHARGING, x - STATUS_BOLT_X, ink);
		x += STATUS_BOLT_ADVANCE;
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
		icon(ICON_BAR_OFFLINE, x, COL_TEXTO);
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

	/* Left: the clock, the Wi-Fi, the headphones. */
	int lw[L_COUNT] = { 0 }, lx[L_COUNT];
	if (current.hour >= 0)
		lw[L_CLOCK] = text_w(&clock_text, TXT_CUERPO);
	status_wifi wifi = status_wifi_icon(&current);
	if (wifi != STATUS_WIFI_NONE)
		lw[L_WIFI] = ICON_S;
	if (current.headset)
		lw[L_HEADSET] = ICON_S;
	int left_end = status_place_left(lw, L_COUNT, STATUS_LEFT, lx);

	/* Right: the battery. */
	status_battery cls = status_battery_class(&current);
	int pct_w = status_battery_pct_shown(&current) >= 0
	            ? text_w(&pct_text, TXT_META) : 0;
	int battery_w = 0, battery_x;
	if (cls != STATUS_BATTERY_NONE)
		battery_w = status_battery_w(current.adapter, pct_w,
		                             cls == STATUS_BATTERY_LOW ||
		                             cls == STATUS_BATTERY_CRITICAL);
	int right_start = status_place_right(&battery_w, 1, STATUS_RIGHT,
	                                     &battery_x);

	/* Centre: the moon alone at the end of the track; left out when it
	 * would come within e2 of either side. */
	int cw[C_COUNT] = { 0 }, cx[C_COUNT], centre_start;
	int sleep_w = current.sleep > 0 ? text_w(&sleep_text, TXT_META) : 0;
	int dl_w = current.downloads > 0 ? text_w(&downloads_text, TXT_META) : 0;
	if (current.sleep >= STATUS_SLEEP_TRACK)
		cw[C_SLEEP] = status_icon_text_w(sleep_w);
	if (current.downloads > 0)
		cw[C_DOWNLOADS] = status_icon_text_w(dl_w);
	int centre_end = status_place_center(cw, C_COUNT, SCREEN_TOP_W / 2, cx,
	                                     &centre_start);
	bool centre_fits = status_groups_clear(left_end, centre_start) &&
	                   status_groups_clear(centre_end, right_start);

	if (lx[L_CLOCK] >= 0)
		ui_text(&clock_text, lx[L_CLOCK], STATUS_CY, TXT_CUERPO, COL_TEXTO);
	if (lx[L_WIFI] >= 0)
		draw_wifi(wifi, lx[L_WIFI]);
	if (lx[L_HEADSET] >= 0)
		icon(ICON_HEADPHONES, lx[L_HEADSET], COL_TEXTO);
	if (battery_x >= 0)
		draw_battery(battery_x, battery_w, cls, pct_w);
	if (centre_fits && cx[C_SLEEP] >= 0)
		icon_text(ICON_SLEEP, cx[C_SLEEP], &sleep_text, sleep_w > 0);
	if (centre_fits && cx[C_DOWNLOADS] >= 0)
		icon_text(ICON_BAR_DOWNLOAD, cx[C_DOWNLOADS], &downloads_text,
		          dl_w > 0);

	drawn = current;
	drawn_lang = lang_get();
	drawn_valid = true;
}
