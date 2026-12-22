#include "announce.h"

#include "draw.h"
#include "icons.h"
#include "list_logic.h"
#include "theme.h"
#include "ui_font.h"

#include <citro2d.h>

#include <stdio.h>

/* Frames in a second: the countdown's unit. */
#define FRAMES_PER_SECOND 60

static C2D_TextBuf text_buf, scratch_buf, count_buf;
static C2D_Text text, count_text;

static str_id shown_id = STR_COUNT;
static int frames = -1;   /* -1: none shows */

static str_id parsed_id = STR_COUNT;
static lang_id parsed_lang = LANG_COUNT;
static int parsed_seconds = -1;

static bool drawn_on;
static str_id drawn_id = STR_COUNT;
static lang_id drawn_lang = LANG_COUNT;
static int drawn_seconds = -1;

bool announce_init(void)
{
	text_buf = C2D_TextBufNew(UI_FIELD_SIZE);
	scratch_buf = C2D_TextBufNew(UI_FIELD_SIZE);
	count_buf = C2D_TextBufNew(16);
	if (!text_buf || !scratch_buf || !count_buf) {
		announce_exit();
		return false;
	}
	return true;
}

void announce_exit(void)
{
	C2D_TextBuf *bufs[] = { &text_buf, &scratch_buf, &count_buf };
	for (size_t i = 0; i < sizeof(bufs) / sizeof(bufs[0]); i++) {
		if (*bufs[i])
			C2D_TextBufDelete(*bufs[i]);
		*bufs[i] = NULL;
	}
	parsed_id = STR_COUNT;
	parsed_seconds = -1;
	frames = -1;
}

void announce_show(str_id id)
{
	shown_id = id;
	frames = 0;
}

void announce_hide(void)
{
	frames = -1;
}

void announce_tick(void)
{
	if (frames >= 0 && ++frames >= BUBBLE_SHOW_LONG)
		frames = -1;
}

/* What the countdown says: whole seconds left, rounded up (4, 3, 2, 1). */
static int seconds_left(void)
{
	int left = BUBBLE_SHOW_LONG - frames;
	return (left + FRAMES_PER_SECOND - 1) / FRAMES_PER_SECOND;
}

bool announce_dirty(void)
{
	bool on = frames >= 0;
	return on != drawn_on ||
	       (on && (shown_id != drawn_id || lang_get() != drawn_lang ||
	               seconds_left() != drawn_seconds));
}

void announce_draw(void)
{
	drawn_on = frames >= 0 && text_buf;
	drawn_id = shown_id;
	drawn_lang = lang_get();
	if (!drawn_on)
		return;
	int seconds = seconds_left();
	drawn_seconds = seconds;
	if (seconds != parsed_seconds) {
		char count[16];
		snprintf(count, sizeof(count), "(%d)", seconds);
		C2D_TextBufClear(count_buf);
		ui_parse(&count_text, count_buf, count);
		C2D_TextOptimize(&count_text);
		parsed_seconds = seconds;
	}
	ui_rect r = list_announce_rect();
	if (parsed_id != shown_id || parsed_lang != lang_get()) {
		/* The card less the icon and the margins: a longer text ends in
		 * "..." (ui_announce keeps it clear of the countdown). */
		C2D_TextBufClear(text_buf);
		ui_parse_fitted(&text, text_buf, scratch_buf, tr(shown_id),
		                TXT_CUERPO, r.w - 2 * SP_3 - ICON_S - SP_1);
		parsed_id = shown_id;
		parsed_lang = lang_get();
	}
	C2D_Image icon = icon_image(ICON_DOWNLOAD);
	ui_announce(r, &icon, &text, &count_text);
}
