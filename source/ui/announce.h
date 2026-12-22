/* An announcement (docs/STYLES.md 5.9): news nobody asked for and worth
 * reading, today only a new version (update_logic.h). Drawn by main.c on
 * the bottom screen over whichever view shows, tab or detail, below the
 * tab bar's own layer: a `clorofila` card floating above where the
 * bubbles and Home's "Show more" sit (list_announce_rect), for
 * BUBBLE_SHOW_LONG frames, the seconds left in its corner. It takes no
 * input: what is under it still answers.
 *
 * Parsed when shown or when the language changes; dirty only when it
 * comes, goes, changes language or its countdown a second (STYLES.md
 * 9). Main thread only. */
#ifndef ANNOUNCE_H
#define ANNOUNCE_H

#include "lang.h"

#include <stdbool.h>

/* After ui_init; false when there is no memory for the text. */
bool announce_init(void);
void announce_exit(void);

/* Shows `text` from the next frame, replacing one that shows. */
void announce_show(str_id text);
/* Gone at once: the tabs end. */
void announce_hide(void);

/* Once per frame with the tabs: counts its time down. */
void announce_tick(void);
bool announce_dirty(void);
/* Over the view, before the tab bar. Nothing while none shows. */
void announce_draw(void);

#endif
