/* Drawing components of the Bisagra system (docs/STYLES.md 5 and 6).
 *
 * Flat and square: opaque colours from theme.h, whole-pixel rectangles drawn
 * with C2D_DrawRectSolid, no gradients (only the screen background has one,
 * in ui_scene), no transparency, no rounded corners. State is a plain flag:
 * every change shows in a single frame. Main thread only. */
#ifndef DRAW_H
#define DRAW_H

#include "layout.h"
#include "theme.h"

#include <citro2d.h>

#include <stdbool.h>

void ui_fill(ui_rect r, u32 color);

/* The raised surface (5.1): hard shadow, 1 px `tinta` outline, flat fill,
 * light band on top and dark band at the bottom. Pressed (6.3), it moves
 * onto its shadow, which is not drawn, and the bands swap. Returns where
 * the surface ended up, for placing its content. */
ui_rect ui_bevel_rect(ui_rect r, u32 fill, u32 light, u32 dark,
                      bool pressed);

/* A non-interactive panel (5.1): `capa` with a 1 px `tinta` outline. */
void ui_panel(ui_rect r);

/* A result row's or a tile's frame in its state (5.3, 5.16, 6.3): at rest
 * a panel; focused, `clorofila` with a `musgo` bottom band; pressed, moved
 * PRESS_SHIFT and filled `musgo`. Returns where its content goes and the
 * inks for its main and secondary text (`tinta` on the accent). Any nudge
 * is the caller's, applied to `r` first. */
ui_rect ui_item_frame(ui_rect r, bool focused, bool pressed, u32 *ink,
                      u32 *meta_ink);

/* The focus border (6.2): 2 px of `lima`, 1 px outside the outline. */
void ui_focus_ring(ui_rect r);

typedef enum {
	UI_BUTTON_PRIMARY,
	UI_BUTTON_SECONDARY,
	UI_BUTTON_DANGER
} ui_button_kind;

typedef struct {
	bool pressed;
	bool focused;
	bool disabled;
} ui_control_look;

/* A button (5.2) in any of the states of 6.1. The icon (may be NULL or have
 * no texture) and the label are centred as a group, label at TXT_CUERPO. */
void ui_button(ui_rect r, ui_button_kind kind, ui_control_look look,
               const C2D_Text *label, const C2D_Image *icon);
/* A square button with only an icon, centred: the player's controls. */
void ui_icon_button(ui_rect r, ui_button_kind kind, ui_control_look look,
                    const C2D_Image *icon);
/* Width of a button's content: icon, gap and label. */
float ui_button_content_width(const C2D_Text *label, bool icon);

/* A button glyph of the button bar (5.6), its left edge at `x` and centred
 * on `cy`. `inverted` while the button is held (6.5). Returns its width. */
int ui_glyph(int x, int cy, const C2D_Text *letter, u32 color,
             bool inverted);
/* The width ui_glyph() will take for `letter`. */
int ui_glyph_width(const C2D_Text *letter);

/* A D-pad glyph (5.6), the size of a letter's: no colour of its own, so
 * `texto_2` like START and SELECT, the icon in `tinta`; inverted, `tinta`
 * with the icon in `texto_2`. Returns its width. */
int ui_glyph_icon(int x, int cy, const C2D_Image *icon, bool inverted);
int ui_glyph_icon_width(void);

/* One action of the button bar: the button's glyph and what it does. */
typedef struct {
	const C2D_Text *letter;
	const C2D_Text *label;
	u32 color;      /* the button's colour (2.5) */
	bool inverted;  /* the button is held (6.5) */
	/* Not NULL: a D-pad glyph with this icon instead of the letter. */
	const C2D_Image *icon;
} ui_hint;

/* The button bar (5.6): a `capa` panel with up to four actions, left to
 * right from the margin. An action whose label is NULL shows its glyph
 * alone, for a bar that would not fit otherwise. */
void ui_button_bar(ui_rect bar, const ui_hint *hints, int count);
/* The same with the last `trailing` actions against the right margin:
 * an action that comes and goes with what is on screen keeps its place. */
void ui_button_bar_split(ui_rect bar, const ui_hint *hints, int count,
                         int trailing);

/* The progress bar's handle: none, at rest, or dragged by the stylus. */
typedef enum {
	UI_HANDLE_NONE,
	UI_HANDLE_REST,
	UI_HANDLE_PRESSED
} ui_handle;

/* A progress (5.4) or volume (5.5) bar in `r`: 1 px `tinta` outline,
 * `capa_alta` track, the download in `musgo` ahead of the progress in
 * `clorofila`, both in thousandths (download < 0: none). With a handle, a
 * HANDLE_W x HANDLE_H one outlined in `tinta`, centred on the end of the
 * progress: `texto` at rest, `lima` while dragged (6.3). */
void ui_progress(ui_rect r, int download, int progress, ui_handle handle);

/* The loading indicator (5.7), centred on (cx, cy): UI_LOADER_BARS bars,
 * UI_LOADER_W px wide in all. `step` advances every LOADER_STEP frames. */
#define UI_LOADER_BARS 3
#define UI_LOADER_W (UI_LOADER_BARS * LOADER_BAR_W + (UI_LOADER_BARS - 1) * SP_1)
void ui_loader(int cx, int cy, int step);

/* The download spinner (spinner_logic.h), centred on (cx, cy): a ring of
 * square blocks whose lit block moves clockwise, on a translucent grey
 * square; `step` advances every LOADER_STEP frames. */
void ui_spinner(int cx, int cy, int step);
/* The ring alone, for a flat background with nothing to veil: the login
 * screens (STYLES.md 7.2). */
void ui_spinner_ring(int cx, int cy, int step);
/* The same ring at an icon's size, filling `box` (ICON_S square), with no
 * veil: the mini player's, in place of its state icon (STYLES.md 5.18). */
void ui_spinner_mini(ui_rect box, int step);

/* A notice (5.8): raised `coral` (error) or `ambar` (warning) surface with
 * an icon, a title and an explanation that wraps inside it, all `tinta`. */
void ui_notice(ui_rect r, bool error, const C2D_Image *icon,
               const C2D_Text *title, const C2D_Text *body);

/* A cover in `box` (5.3, 7.5): 1 px `tinta` outline, the image fitted
 * inside and centred; without `image` (NULL or no texture), a `capa_alta`
 * square with the note icon centred in `texto_2`, so the layout does not
 * move when the image arrives. */
void ui_art(ui_rect box, const C2D_Image *image);
/* The same with another icon (icons.h) where the cover goes: Liked Songs
 * has a heart instead of a cover. */
void ui_art_or(ui_rect box, const C2D_Image *image, int icon);

/* A raised `capa_alta` bubble with an icon and a message (5.9). */
void ui_bubble(ui_rect r, const C2D_Image *icon, const C2D_Text *text);
/* An announcement (5.9) in `r` (list_announce_rect): `clorofila` with the
 * primary button's bevel, the icon and the text centred together in
 * `tinta` and centred both ways, and `count` (the seconds left, "(4)";
 * NULL for none) in t_meta in its top right corner. */
void ui_announce(ui_rect r, const C2D_Image *icon, const C2D_Text *text,
                 const C2D_Text *count);
float ui_bubble_content_width(const C2D_Text *text);
/* The same bubble with the loading indicator (5.7) where the icon goes:
 * the floating "Searching..." over the top screen. */
void ui_bubble_loading(ui_rect r, int step, const C2D_Text *text);
float ui_bubble_loading_content_width(const C2D_Text *text);

/* Text whose line is vertically centred on `cy`, at whole pixels. */
void ui_text(const C2D_Text *text, int x, int cy, float scale, u32 color);
/* The same, centred on `cx`. Only for single-message screens (3.3). */
void ui_text_centered(const C2D_Text *text, int cx, int cy, float scale,
                      u32 color);
float ui_text_width(const C2D_Text *text, float scale);
/* Text wrapped at word boundaries to `width`, its first line's top at
 * `y`. */
void ui_text_wrapped(const C2D_Text *text, int x, int y, float scale,
                     u32 color, int width);
/* The same, every line centred on `cx`. Single-message screens (3.3). */
void ui_text_wrapped_centered(const C2D_Text *text, int cx, int y,
                              float scale, u32 color, int width);
/* Height of one line of the system font at `scale`, in whole pixels. */
int ui_line_height(float scale);

/* Width of `string` at `scale`, parsed into `scratch` (which it clears). */
float ui_measure(C2D_TextBuf scratch, const char *string, float scale);

/* The longest a fitted string gets: the source plus "...". */
#define UI_FIELD_SIZE 136

/* Parses `string` into `buf`, cut with "..." to `width` px at `scale`
 * (3.3); `scratch` (UI_FIELD_SIZE glyphs) is used for measuring. */
void ui_parse_fitted(C2D_Text *text, C2D_TextBuf buf, C2D_TextBuf scratch,
                     const char *string, float scale, int width);

/* Text that rolls inside `width` px from `x` (marquee_logic.h): drawn
 * `offset` px to the left, a second copy MARQUEE_GAP px behind it, and
 * both clipped to the box. `screen_w` is the width of the screen being
 * drawn, for the scissor. */
void ui_text_marquee(const C2D_Text *text, int x, int cy, float scale,
                     u32 color, int width, int offset, int screen_w);

/* A mask icon in `color`, top-left at (x, y), at its own size. */
void ui_icon(const C2D_Image *icon, int x, int y, u32 color);

/* A page's header in Settings (5.19): a small square secondary button with
 * the back chevron, focusable and pressed like any button (B presses it
 * too); the page's name (`title`, fitted to settings_header_title_w) in
 * `t_titulo` beside it; and a 1 px `capa_luz` rule across, under it. Laid
 * out by settings_nav_logic.h. */
void ui_page_header(ui_rect r, bool pressed, bool focused,
                    const C2D_Text *title);

/* What a settings row (5.20) shows on its right, which says what it is. */
typedef enum {
	UI_TRAIL_NONE,      /* an action */
	UI_TRAIL_CHEVRON,   /* opens something: ">" after its value */
	UI_TRAIL_SWITCH,    /* on or off (5.21) */
	UI_TRAIL_CHECK      /* an option of a picker: a check if chosen */
} ui_trailing;

typedef struct {
	const C2D_Text *label;
	const C2D_Text *value;    /* NULL: none */
	const C2D_Text *chevron;  /* ">", for UI_TRAIL_CHEVRON */
	ui_trailing trailing;
	bool on;                  /* the switch's state, or the check shown */
} ui_setting;

/* A settings row (5.20) in `r`: a list row's frame (5.3, 6.3) with the
 * label on the left and, on the right, the value and what `trailing`
 * says. Disabled (6.1), its text is `texto_off`. */
void ui_setting_row(ui_rect r, ui_control_look look, const ui_setting *s);
/* How wide the value may be in a row `w` px wide: what the label and the
 * right side leave, for fitting it with "..." (3.3). */
int ui_setting_value_room(int w, const ui_setting *s);

/* A switch (5.21) in `r` (28 x 16): a 1 px `tinta` track, `sombra` with
 * a `texto_2` knob on the left when off, `clorofila` with a `tinta` knob
 * on the right when on. The knob's place says it without the colour. */
void ui_switch(ui_rect r, bool on);
#define UI_SWITCH_W 28
#define UI_SWITCH_H 16

/* A category of Settings (7.8) as a list row (5.3): its icon in a
 * `capa_alta` square where the thumbnail goes, the name, its summary
 * under it and a chevron. Either text may be NULL. */
void ui_category_row(ui_rect r, bool focused, bool pressed, int icon,
                     const C2D_Text *name, const C2D_Text *summary,
                     const C2D_Text *chevron);

#endif
