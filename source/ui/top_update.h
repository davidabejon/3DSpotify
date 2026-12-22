/* The top screen on Settings' Updates page (docs/STYLES.md 7.8): the same
 * panel as any page's (settings_top_layout.h), with what the check found
 * instead of the focused row: the page's name, the state ("Version v1.4.0
 * is available"), the installed and the latest versions, and under them,
 * filling the panel, how to install a new one, the release's date and its
 * notes, word-wrapped. Before any answer, the focused row's description.
 *
 * The notes are read here: while "What's new" is open (main.c) the D-pad
 * scrolls them, a line up or down, a page left or right, as an artist's
 * biography (7.11). The indicator (5.11) shows whenever they do not fit.
 *
 * Wrapped when the status, the language, the mini player, the bar or the
 * focused row changes; a page of lines parsed at a time as it scrolls.
 * Main thread only. */
#ifndef TOP_UPDATE_H
#define TOP_UPDATE_H

#include "update_logic.h"

#include <stdbool.h>

/* After ui_init; false when there is no memory for the text. */
bool top_update_init(void);
void top_update_exit(void);

/* What to show: kept by the caller, which bumps its serial on change. */
void top_update_set(const update_status *status);

/* Reading the notes: the scroll goes back to the top when it ends. */
void top_update_set_reading(bool on);
bool top_update_reading(void);
/* By `lines`, clamped to what was wrapped last. */
void top_update_scroll(int lines);
/* How many lines a page shows, for left and right. */
int top_update_page_lines(void);

bool top_update_dirty(void);
/* `mini` and `bar` as top_settings_draw. */
void top_update_draw(bool mini, bool bar);

#endif
