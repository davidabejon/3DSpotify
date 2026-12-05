#include "top_status.h"

#include "draw.h"
#include "status_layout.h"
#include "theme.h"
#include "ui_font.h"

#include <citro2d.h>

#include <stdio.h>

#define TEXT_GLYPHS 32

/* The console's group, right to left from x 388. */
enum { R_CLOCK, R_COUNT };

static C2D_TextBuf text_buf;
static C2D_Text clock_text;

static status_sample current, parsed, drawn;
static bool parsed_valid, drawn_valid;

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
	return !drawn_valid || !status_same(&current, &drawn);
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
	if (parsed_valid && status_same(&current, &parsed))
		return;
	C2D_TextBufClear(text_buf);
	char text[16] = "";
	if (current.hour >= 0)
		snprintf(text, sizeof(text), "%02d:%02d", current.hour,
		         current.minute);
	parse(&clock_text, text);
	parsed = current;
	parsed_valid = true;
}

static int text_w(const C2D_Text *text, float scale)
{
	return ui_px_ceil(ui_text_width(text, scale));
}

void top_status_draw(void)
{
	ensure_parsed();
	int w[R_COUNT] = { 0 }, x[R_COUNT];
	if (current.hour >= 0)
		w[R_CLOCK] = text_w(&clock_text, TXT_CUERPO);
	status_place_right(w, R_COUNT, STATUS_RIGHT, x);
	if (x[R_CLOCK] >= 0)
		ui_text(&clock_text, x[R_CLOCK], STATUS_CY, TXT_CUERPO, COL_TEXTO);
	drawn = current;
	drawn_valid = true;
}
