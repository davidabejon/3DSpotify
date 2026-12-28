#include "top_update.h"

#include "draw.h"
#include "lang.h"
#include "settings_top_layout.h"
#include "text_wrap.h"
#include "theme.h"
#include "ui_font.h"
#include "view_settings.h"

#include <citro2d.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The most lines the body wraps into: the notes are at most
 * UPDATE_NOTES_MAX bytes, a few hundred lines of t_cuerpo at worst. */
#define BODY_LINES_MAX 240
/* The most a page shows: the panel's height in lines, with room. */
#define BODY_VISIBLE_MAX 16
/* The title, the state and the versions; then a page of body lines. */
#define HEAD_GLYPHS 384
#define BODY_GLYPHS (BODY_VISIBLE_MAX * TEXT_WRAP_LINE_MAX)

static C2D_TextBuf head_buf, body_buf, measure_buf;
static C2D_Text title_text, state_text, versions_text;
/* A line in up to three pieces: before the highlighted name, the name
 * (`clorofila`) and after it; a line without one is all `body_text`. */
static C2D_Text body_text[BODY_VISIBLE_MAX];
static C2D_Text body_hl[BODY_VISIBLE_MAX], body_post[BODY_VISIBLE_MAX];
static bool has_pre[BODY_VISIBLE_MAX], has_hl[BODY_VISIBLE_MAX],
            has_post[BODY_VISIBLE_MAX];
static int hl_x[BODY_VISIBLE_MAX], post_x[BODY_VISIBLE_MAX];
static int body_shown;

/* The name the install advice highlights: the same in every language. */
#define HIGHLIGHT_NAME "Universal Updater"

static const update_status *status;
static bool reading;
static int scroll;

/* The whole body, wrapped (malloc'd once: 38 KB). */
static char (*lines)[TEXT_WRAP_LINE_MAX];
static int total;
/* Where each wrapped line's highlight starts, and its length; -1: none. */
static short hl_at[BODY_LINES_MAX], hl_len[BODY_LINES_MAX];

/* What the text was made for. */
typedef struct {
	unsigned serial;
	update_state state;
	lang_id lang;
	bool mini, bar, reading;
	str_id desc;
} update_key;
static update_key wrapped;
static bool wrapped_valid;
static int parsed_first = -1, parsed_visible;

/* What was drawn. */
static update_key drawn;
static int drawn_scroll;
static bool drawn_valid;
/* What the last draw was for, for the scroll between draws. */
static bool last_mini, last_bar;

bool top_update_init(void)
{
	head_buf = C2D_TextBufNew(HEAD_GLYPHS);
	body_buf = C2D_TextBufNew(BODY_GLYPHS);
	measure_buf = C2D_TextBufNew(TEXT_WRAP_LINE_MAX);
	lines = malloc(BODY_LINES_MAX * sizeof(lines[0]));
	if (!head_buf || !body_buf || !measure_buf || !lines) {
		top_update_exit();
		return false;
	}
	return true;
}

void top_update_exit(void)
{
	C2D_TextBuf *bufs[] = { &head_buf, &body_buf, &measure_buf };
	for (size_t i = 0; i < sizeof(bufs) / sizeof(bufs[0]); i++) {
		if (*bufs[i])
			C2D_TextBufDelete(*bufs[i]);
		*bufs[i] = NULL;
	}
	free(lines);
	lines = NULL;
	total = 0;
	wrapped_valid = drawn_valid = false;
	parsed_first = -1;
}

void top_update_set(const update_status *s)
{
	status = s;
}

/* --- Text -------------------------------------------------------------- */

/* The focused row's description: what shows before there is a release. */
static str_id focused_desc(void)
{
	settings_top_info info;
	view_settings_top_info(&info);
	return info.desc;
}

static update_key key_now(bool mini, bool bar)
{
	update_key k;
	memset(&k, 0, sizeof(k));
	k.serial = status ? status->serial : 0;
	k.state = status ? status->state : UPDATE_IDLE;
	k.lang = lang_get();
	k.mini = mini;
	k.bar = bar;
	/* The notes wrap wider on their own page. */
	k.reading = reading;
	/* Only while it shows: with a release, moving the focus changes
	 * nothing up here. */
	bool release = status && status->tag[0];
	k.desc = release ? STR_COUNT : focused_desc();
	return k;
}

static float measure_body(const char *string, void *ctx)
{
	(void)ctx;
	return ui_measure(measure_buf, string, TXT_CUERPO);
}

/* One paragraph (no '\n') onto the body; an empty one is a blank line. */
static void wrap_paragraph(const char *text, size_t len)
{
	if (total >= BODY_LINES_MAX)
		return;
	if (len == 0) {
		lines[total++][0] = '\0';
		return;
	}
	static char para[UPDATE_NOTES_MAX];
	if (len >= sizeof(para))
		len = sizeof(para) - 1;
	memcpy(para, text, len);
	para[len] = '\0';
	int width = reading ? update_page_rect(last_bar).w
	                    : settings_top_body_w();
	total += text_wrap(para, (float)width,
	                   BODY_LINES_MAX - total, measure_body, NULL,
	                   lines + total);
}

/* A text of paragraphs split by '\n'. */
static void wrap_text(const char *text)
{
	const char *p = text;
	for (;;) {
		const char *nl = strchr(p, '\n');
		size_t len = nl ? (size_t)(nl - p) : strlen(p);
		wrap_paragraph(p, len);
		if (!nl)
			break;
		p = nl + 1;
	}
}

/* Marks `name` in lines [from, to): whole on a line, or cut where the wrap
 * broke it, its first word ending one line and the rest starting the
 * next. */
static void mark_highlight(int from, int to, const char *name)
{
	const char *space = strchr(name, ' ');
	size_t head = space ? (size_t)(space - name) : strlen(name);
	const char *tail = space ? space + 1 : NULL;
	for (int i = from; i < to; i++) {
		const char *at = strstr(lines[i], name);
		if (at) {
			hl_at[i] = (short)(at - lines[i]);
			hl_len[i] = (short)strlen(name);
			continue;
		}
		size_t n = strlen(lines[i]);
		if (!tail || i + 1 >= to || n < head ||
		    strncmp(lines[i] + n - head, name, head) != 0 ||
		    strncmp(lines[i + 1], tail, strlen(tail)) != 0)
			continue;
		hl_at[i] = (short)(n - head);
		hl_len[i] = (short)head;
		hl_at[i + 1] = 0;
		hl_len[i + 1] = (short)strlen(tail);
		i++;
	}
}

static const char *state_line(char *buf, size_t size)
{
	update_state state = status ? status->state : UPDATE_IDLE;
	switch (state) {
	case UPDATE_CHECKING:
		return tr(STR_UPDATE_CHECKING);
	case UPDATE_CURRENT:
		return tr(STR_UPDATE_CURRENT);
	case UPDATE_AVAILABLE:
		snprintf(buf, size, tr(STR_UPDATE_AVAILABLE_FMT), status->tag);
		return buf;
	case UPDATE_FAILED:
		return tr(STR_UPDATE_FAILED);
	case UPDATE_OFFLINE:
		return tr(STR_UPDATE_OFFLINE);
	default:
		return tr(STR_UPDATE_IDLE);
	}
}

/* The head, and the body wrapped whole. */
static void wrap(const update_key *k)
{
	int w = settings_top_text_w();
	char buf[160];
	C2D_TextBufClear(head_buf);
	ui_parse_fitted(&title_text, head_buf, measure_buf,
	                tr(STR_SETTINGS_CAT_UPDATES), TXT_TITULO, w);
	ui_parse_fitted(&state_text, head_buf, measure_buf,
	                state_line(buf, sizeof(buf)), TXT_CABEZA, w);
	bool release = status && status->tag[0];
	if (release)
		snprintf(buf, sizeof(buf), tr(STR_UPDATE_VERSIONS_FMT),
		         update_installed(), status->tag);
	else
		snprintf(buf, sizeof(buf), tr(STR_UPDATE_INSTALLED_FMT),
		         update_installed());
	ui_parse_fitted(&versions_text, head_buf, measure_buf, buf, TXT_CUERPO, w);

	total = 0;
	for (int i = 0; i < BODY_LINES_MAX; i++)
		hl_at[i] = -1;
	if (release) {
		if (status->state == UPDATE_AVAILABLE) {
			wrap_text(tr(STR_UPDATE_HOW_TO));
			mark_highlight(0, total, HIGHLIGHT_NAME);
			wrap_paragraph("", 0);
		}
		if (status->date[0]) {
			snprintf(buf, sizeof(buf), tr(STR_UPDATE_PUBLISHED_FMT),
			         status->date);
			wrap_text(buf);
			wrap_paragraph("", 0);
		}
		wrap_text(status->notes[0] ? status->notes : tr(STR_UPDATE_NO_NOTES));
	} else if (k->desc < STR_COUNT) {
		wrap_text(tr(k->desc));
	}
	wrapped = *k;
	wrapped_valid = true;
	parsed_first = -1;
}

static int visible_lines(bool mini, bool bar)
{
	int n = reading ? update_page_lines(bar)
	                : settings_top_body_lines(mini, bar);
	return n > BODY_VISIBLE_MAX ? BODY_VISIBLE_MAX : n;
}

static int max_scroll(bool mini, bool bar)
{
	int max = total - visible_lines(mini, bar);
	return max > 0 ? max : 0;
}

/* --- Reading ----------------------------------------------------------- */

void top_update_set_reading(bool on)
{
	reading = on;
	if (!on)
		scroll = 0;
}

bool top_update_reading(void)
{
	return reading;
}

void top_update_scroll(int delta)
{
	scroll += delta;
	int max = max_scroll(last_mini, last_bar);
	if (scroll > max)
		scroll = max;
	if (scroll < 0)
		scroll = 0;
}

int top_update_page_lines(void)
{
	int n = visible_lines(last_mini, last_bar);
	return n > 1 ? n - 1 : 1;
}

/* --- Drawing ----------------------------------------------------------- */

static void parse_piece(C2D_Text *text, const char *s, size_t n)
{
	char piece[TEXT_WRAP_LINE_MAX];
	memcpy(piece, s, n);
	piece[n] = '\0';
	ui_parse(text, body_buf, piece);
	C2D_TextOptimize(text);
}

/* Visible line `slot`, wrapped line `line`: whole, or in its pieces. The
 * spaces before the name go with it, so no piece ends in one: each piece
 * starts where the one before it measured. */
static void parse_line(int slot, int line)
{
	const char *s = lines[line];
	size_t n = strlen(s);
	has_hl[slot] = has_post[slot] = false;
	if (hl_at[line] < 0 || (size_t)(hl_at[line] + hl_len[line]) > n) {
		has_pre[slot] = n > 0;
		if (has_pre[slot])
			parse_piece(&body_text[slot], s, n);
		return;
	}
	size_t at = (size_t)hl_at[line];
	size_t end = at + (size_t)hl_len[line];
	while (at > 0 && s[at - 1] == ' ')
		at--;
	has_pre[slot] = at > 0;
	has_hl[slot] = true;
	has_post[slot] = end < n;
	hl_x[slot] = post_x[slot] = 0;
	if (has_pre[slot]) {
		parse_piece(&body_text[slot], s, at);
		hl_x[slot] = ui_px_ceil(ui_text_width(&body_text[slot], TXT_CUERPO));
	}
	parse_piece(&body_hl[slot], s + at, end - at);
	post_x[slot] = hl_x[slot] +
	               ui_px_ceil(ui_text_width(&body_hl[slot], TXT_CUERPO));
	if (has_post[slot])
		parse_piece(&body_post[slot], s + end, n - end);
}

bool top_update_dirty(void)
{
	update_key k = key_now(last_mini, last_bar);
	return !drawn_valid || memcmp(&k, &drawn, sizeof(k)) != 0 ||
	       scroll != drawn_scroll;
}

void top_update_draw(bool mini, bool bar)
{
	last_mini = mini;
	last_bar = bar;
	update_key k = key_now(mini, bar);
	if (!wrapped_valid || memcmp(&k, &wrapped, sizeof(k)) != 0)
		wrap(&k);
	int visible = visible_lines(mini, bar);
	int max = max_scroll(mini, bar);
	if (scroll > max)
		scroll = max;
	int first = scroll;
	if (first != parsed_first || visible != parsed_visible) {
		C2D_TextBufClear(body_buf);
		body_shown = 0;
		for (int i = 0; i < visible && first + i < total; i++) {
			parse_line(i, first + i);
			body_shown++;
		}
		parsed_first = first;
		parsed_visible = visible;
	}

	/* Read, the notes alone, in `texto`; otherwise under the panel's head,
	 * in `texto_2`, as a description. */
	int x = settings_top_text_x();
	int cy = settings_top_desc_cy(bar, true, 0);
	ui_rect track = settings_top_scroll_track(mini, bar);
	u32 ink = COL_TEXTO_2;
	if (reading) {
		ui_rect page = update_page_rect(bar);
		x = page.x;
		cy = page.y + SETTINGS_TOP_LINE_H / 2;
		track = (ui_rect){ SCREEN_TOP_W - SP_3 - SETTINGS_TOP_SCROLL_W,
		                   page.y, SETTINGS_TOP_SCROLL_W, page.h };
		ink = COL_TEXTO;
	} else {
		ui_panel(settings_top_panel_rect(mini, bar));
		ui_text(&title_text, x, settings_top_title_cy(bar), TXT_TITULO,
		        COL_TEXTO);
		ui_fill(settings_top_rule_rect(bar), COL_CAPA_LUZ);
		ui_text(&state_text, x, settings_top_label_cy(bar), TXT_CABEZA,
		        COL_TEXTO);
		ui_text(&versions_text, x, settings_top_value_cy(bar), TXT_CUERPO,
		        COL_CLOROFILA);
	}
	for (int i = 0; i < body_shown; i++, cy += SETTINGS_TOP_LINE_H) {
		if (has_pre[i])
			ui_text(&body_text[i], x, cy, TXT_CUERPO, ink);
		if (has_hl[i])
			ui_text(&body_hl[i], x + hl_x[i], cy, TXT_CUERPO,
			        COL_CLOROFILA);
		if (has_post[i])
			ui_text(&body_post[i], x + post_x[i], cy, TXT_CUERPO, ink);
	}
	/* 5.11: only when it does not fit. */
	if (total > visible && visible > 0) {
		track.h = visible * SETTINGS_TOP_LINE_H;
		int thumb_h = track.h * visible / total;
		if (thumb_h < SP_3)
			thumb_h = SP_3;
		int thumb_y = track.y + (track.h - thumb_h) * first / (max ? max : 1);
		ui_fill(track, COL_CAPA_LUZ);
		ui_fill((ui_rect){ track.x, thumb_y, track.w, thumb_h },
		        COL_CLOROFILA);
	}

	drawn = k;
	drawn_scroll = scroll;
	drawn_valid = true;
}
