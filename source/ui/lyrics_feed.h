/* The current track's lyrics, fetched in the background (lyrics3ds.h): one
 * lookup per track, below the decoder (STYLES.md 9). Every lookup sends
 * the track's title, artist, album and length to lrclib.net, a third
 * party. Main thread only. */
#ifndef LYRICS_FEED_H
#define LYRICS_FEED_H

#include "lyrics_logic.h"

#include "../platform3ds/lyrics3ds.h"
#include "../platform3ds/spclient.h"

#include <stdbool.h>

/* Once per frame. `track` is what plays, NULL for none or with the setting
 * off; `may_ask` is lyrics_may_ask's. It never waits. */
void lyrics_feed_tick(const sp_track *track, bool may_ask);

lyrics_state lyrics_feed_state(void);

/* The track's lyrics while the state is LYRICS_READY, else NULL. */
const lyrics_doc *lyrics_feed_doc(void);

/* Changes with every document received. */
unsigned lyrics_feed_serial(void);

/* Joins the worker, before the network goes away. */
void lyrics_feed_stop(void);

#endif
