/* The lyrics on the top screen, in the big cover's place (STYLES.md 7.5):
 * synced ones follow the playback, plain ones are scrolled with the Circle
 * Pad. Words wrap, nothing is cut. Per 9, a repaint only when the current
 * line, the page, the document or the status bar changes. Main thread
 * only. */
#ifndef TOP_LYRICS_H
#define TOP_LYRICS_H

#include "../platform3ds/lyrics3ds.h"

#include <stdbool.h>
#include <stdint.h>

bool top_lyrics_init(void);
void top_lyrics_exit(void);

/* Once per frame while they show. `doc` must stay valid until the next
 * call; `serial` changes with every document. */
void top_lyrics_set(const lyrics_doc *doc, unsigned serial,
                    uint32_t position_ms, bool bar);

/* Plain lyrics: the page moves `lines` down (up when negative). Synced ones
 * follow the music and ignore it. */
void top_lyrics_scroll(int lines);

bool top_lyrics_dirty(void);
void top_lyrics_draw(void);

#endif
