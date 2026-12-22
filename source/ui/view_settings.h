/* The Settings tab (docs/STYLES.md 7.8): a stack of pages drawn from
 * settings_model.h. The root lists the categories, each with a summary
 * of its state; a category's page has its header (a link back) and its
 * rows, each showing what kind of control it is: a switch, a choice with
 * its value, a way to another page, or an action. The downloads manager
 * (view_downloads.h) is a page of the stack that draws and runs itself.
 *
 * The view draws any page by the kinds of its rows (settings_nav_logic.h
 * lays them out), so a new option needs no change here. It keeps no
 * setting: main.c hands it the values and the summaries, and applies what
 * the events ask for.
 *
 * Input follows STYLES.md 6 like the other views: the D-pad moves the
 * focus, A acts on it, B goes up a level (on the root, to Home), the
 * stylus taps a row (acting on lifting it) or the header, and drags a
 * long page. A choice opens a picker of its options, where A chooses one
 * and goes back; left and right step through them without opening it.
 * Pressed states show for at least ANIM_PRESS_MIN frames; a switch or an
 * option changes at once, and what opens or leaves waits for its press to
 * be seen. SELECT still switches the language from any tab. Main thread
 * only. */
#ifndef VIEW_SETTINGS_H
#define VIEW_SETTINGS_H

#include "settings_model.h"

#include <3ds.h>

#include <stdbool.h>

typedef enum {
	SETTINGS_EVENT_NONE,
	/* A switch, a choice (left or right on it) or a picker's option:
	 * `id` takes `value` (the switch's 0 or 1, the option's index). The
	 * row shows it once view_settings_set_value says so. */
	SETTINGS_EVENT_SET,
	/* An action: run `id`. */
	SETTINGS_EVENT_RUN,
	/* SELECT: the next language. */
	SETTINGS_EVENT_LANGUAGE,
	/* B on the root: back to the Home tab. */
	SETTINGS_EVENT_BACK
} settings_event_kind;

typedef struct {
	settings_event_kind kind;
	settings_id id;
	int value;
} settings_event;

/* After ui_init and icons_init. */
bool view_settings_init(void);
void view_settings_exit(void);

/* A new session: back to the root. */
void view_settings_reset(void);
/* Switching to the tab: resets the animations and forces a repaint. */
void view_settings_enter(void);
/* Leaving the tab: a picker left open closes (a list of options found
 * open days later is confusing); the pages and the manager stay. */
void view_settings_leave(void);

/* What a row shows. A switch: 0 or 1; a choice: its option; an action
 * that stops the music: 1 while it would (it then asks for a second A).
 * The language is lang_get()'s. */
void view_settings_set_value(settings_id id, int value);
/* A navigation row's summary, a category's (which otherwise shows its
 * first row's value) or a choice's (instead of its option, while it
 * says more): copied, compared, cheap to call every frame. */
void view_settings_set_summary(settings_id id, const char *text);
/* A bubble (5.9) with what an action did, for BUBBLE_SHOW frames. */
void view_settings_notice(str_id text);

/* Once per frame, after hidScanInput, unless the manager shows. START
 * and the tabs stay with the caller. */
settings_event view_settings_update(u32 down);

/* The root is on screen: the top screen shows the account (top_about.h). */
bool view_settings_at_root(void);
/* The downloads manager is the page on screen: view_downloads.h runs and
 * draws it, and its top screen card shows. */
bool view_settings_in_manager(void);
/* Its B: back to the Downloads page, the focus on its row. */
void view_settings_close_manager(void);
/* The Updates page is on screen: top_update.h draws the top screen. */
bool view_settings_in_updates(void);
/* "What's new" is open: main.c has the D-pad, A and B (it scrolls the
 * notes and closes them), and the bar says so. */
void view_settings_set_reading(bool on);

bool view_settings_dirty(void);

/* What the top screen says on a page (top_settings.h): the page's name,
 * the focused row, its value (a switch's "On" or "Off", a choice's
 * option; empty for none) and what it does (STR_COUNT for nothing). On a
 * picker, the option, and its own description or else the choice's. In
 * the current language; zeroed first, so two can be compared whole. */
#define SETTINGS_TOP_TEXT 128
typedef struct {
	str_id title;
	str_id desc;
	char label[SETTINGS_TOP_TEXT];
	char value[SETTINGS_TOP_TEXT];
} settings_top_info;

void view_settings_top_info(settings_top_info *out);

/* The bottom screen; the top one is top.h's. */
void view_settings_draw_bottom(void);

#endif
