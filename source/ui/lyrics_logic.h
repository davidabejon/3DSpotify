/* When lyrics are asked for, what X does with them and when they show
 * (STYLES.md 7.5). Pure C with no 3DS headers, tested in
 * tests/native_logic_test.c. */
#ifndef LYRICS_LOGIC_H
#define LYRICS_LOGIC_H

#include <stdbool.h>

/* Where the current track's lyrics are (lyrics_feed.h). */
typedef enum {
	LYRICS_IDLE,        /* no track, or the setting is off */
	LYRICS_WAITING,     /* not asked for yet */
	LYRICS_SEARCHING,
	LYRICS_READY,
	LYRICS_NONE,        /* none known: not asked again for this track */
	LYRICS_ERROR        /* the lookup failed: not retried either */
} lyrics_state;

/* What the bubble says after X, if anything. */
typedef enum {
	LYRICS_SAY_NOTHING,
	LYRICS_SAY_OFF,
	LYRICS_SAY_OFFLINE,
	LYRICS_SAY_SEARCHING,
	LYRICS_SAY_NONE,
	LYRICS_SAY_ERROR
} lyrics_notice;

/* A lookup goes out only with the setting on and a connection, and never
 * while a track is being prepared. */
static inline bool lyrics_may_ask(bool setting, bool online, bool playing,
                                  bool preparing)
{
	return setting && online && playing && !preparing;
}

/* X: `*on` is whether the lyrics are wanted on the top screen. It changes
 * only when there is something to show, or may be: otherwise the bubble
 * says why. While they are being looked for, X asks for them to show as
 * they arrive, or takes that back. */
static inline lyrics_notice lyrics_toggle(bool *on, bool setting, bool online,
                                          lyrics_state state)
{
	if (!setting)
		return LYRICS_SAY_OFF;
	switch (state) {
	case LYRICS_READY:
		*on = !*on;
		return LYRICS_SAY_NOTHING;
	case LYRICS_NONE:
		return LYRICS_SAY_NONE;
	case LYRICS_ERROR:
		return LYRICS_SAY_ERROR;
	case LYRICS_WAITING:
	case LYRICS_SEARCHING:
		if (state == LYRICS_WAITING && !online)
			return LYRICS_SAY_OFFLINE;
		*on = !*on;
		return *on ? LYRICS_SAY_SEARCHING : LYRICS_SAY_NOTHING;
	default:
		return LYRICS_SAY_NOTHING;
	}
}

/* Whether they take the cover's place. */
static inline bool lyrics_shows(bool on, bool setting, lyrics_state state)
{
	return on && setting && state == LYRICS_READY;
}

#endif
