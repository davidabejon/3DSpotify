/* The top screen on a page of Settings (docs/STYLES.md 7.8): a `capa`
 * panel that says where you are and what the focused row does: the
 * page's name, the row, its value and a short description, laid out by
 * settings_top_layout.h. view_settings_top_info says what; the root keeps
 * the account and the credits (top_about.h) and the manager its own card.
 *
 * Parsed only when what it shows, the language or the mini player
 * changes; drawn only when top.c asks (STYLES.md 9). Main thread only. */
#ifndef TOP_SETTINGS_H
#define TOP_SETTINGS_H

#include <stdbool.h>

/* After ui_init; false when there is no memory for the text. */
bool top_settings_init(void);
void top_settings_exit(void);

bool top_settings_dirty(void);
/* With `mini` the panel ends above the mini player (5.18) and the
 * description loses a line. With `bar` it starts under the status bar
 * (settings_top_layout.h). */
void top_settings_draw(bool mini, bool bar);

#endif
