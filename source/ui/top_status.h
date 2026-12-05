/* The status bar at the top of the top screen (docs/STYLES.md 5.22): the
 * headphones, the Wi-Fi, the clock and the battery on the right; the sleep
 * timer and the downloads waiting on the left; over whatever the top
 * screen shows. The layout is in
 * status_layout.h, what it shows in status_logic.h; top.c draws it after
 * the rest, only while it shows (Settings > General).
 *
 * Per STYLES.md 9 it only asks for a frame when what it draws changes:
 * the minute, in practice, and the battery's, the Wi-Fi's or the app's
 * state. Its texts are parsed only then. Main thread
 * only. */
#ifndef TOP_STATUS_H
#define TOP_STATUS_H

#include "status_logic.h"

#include <stdbool.h>

/* After ui_init; false when there is no memory for its text. */
bool top_status_init(void);
void top_status_exit(void);

/* What the console said, from main.c's poll. Copied. */
void top_status_set(const status_sample *s);

/* Whether what it draws changed since it was last drawn. */
bool top_status_dirty(void);

/* Forces a repaint. */
void top_status_invalidate(void);

void top_status_draw(void);

#endif
