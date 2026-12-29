/* What the top screen shows with the tabs (STYLES.md 7.4, 7.5, 7.8,
 * 7.12): the logo while no music plays, else the "now playing" card, or
 * the big cover on the Playing tab; on Settings' root, always the account
 * and the credits, and on its pages what the focused row does; the card
 * of a detail, or of a preview, over any of them; and on Search's results,
 * the strip of kinds above that card; with music on and the top screen
 * busy, the mini player in a corner (5.18). Pure C with no 3DS headers,
 * tested in tests/native_logic_test.c. */
#ifndef TOP_LOGIC_H
#define TOP_LOGIC_H

#include "player_logic.h"
#include "tabs_logic.h"

#include <stdbool.h>

typedef enum {
	TOP_LOGO,
	TOP_NOW_CARD,
	TOP_ART_BIG,
	/* The player's lyrics, in the big cover's place (top_lyrics.h). */
	TOP_LYRICS,
	/* The detail on top of the active tab, or the focused tile or result
	 * previewed: its card (STYLES.md 7.12). */
	TOP_DETAIL,
	/* Settings: the account, the credits and the licence over the
	 * darkened logo (top_about.h, STYLES.md 7.8). */
	TOP_ABOUT,
	/* Settings with the downloads manager open: its card
	 * (view_downloads.h). */
	TOP_DOWNLOADS,
	/* A page of Settings: where it is and what the focused row does
	 * (top_settings.h). */
	TOP_SETTINGS,
	/* Settings' Updates page: the versions and the release's notes
	 * (top_update.h), in the same panel. */
	TOP_UPDATES
} top_mode;

/* Where Settings is: its root, a page or a picker, the manager, or the
 * Updates page. */
typedef enum {
	TOP_SETTINGS_ROOT,
	TOP_SETTINGS_PAGE,
	TOP_SETTINGS_MANAGER,
	TOP_SETTINGS_UPDATES
} top_settings_level;

/* Music counts as playing while loading, playing (paused too), once
 * finished, which keeps the last cover and a full bar (7.6), and once
 * restored, stopped where it was left. Idle and failed show the logo. */
static inline bool top_music_on(player_phase phase)
{
	return phase == PLAYER_PHASE_LOADING ||
	       phase == PLAYER_PHASE_PLAYING ||
	       phase == PLAYER_PHASE_FINISHED || phase == PLAYER_PHASE_RESTORED;
}

/* `detail_on`: the active tab shows a detail, which takes the top screen
 * whatever plays. */
static inline top_mode top_mode_for(app_tab tab, player_phase phase,
                                    bool detail_on)
{
	if (detail_on)
		return TOP_DETAIL;
	if (tab == TAB_SETTINGS)
		return TOP_ABOUT;
	if (!top_music_on(phase))
		return TOP_LOGO;
	return tab == TAB_PLAYER ? TOP_ART_BIG : TOP_NOW_CARD;
}

/* The queue's page (7.16) shows the "now playing" card, with its times,
 * where the player shows the big cover. */
static inline top_mode top_mode_in_queue(top_mode mode, bool queue_page)
{
	return queue_page && mode == TOP_ART_BIG ? TOP_NOW_CARD : mode;
}

/* X on the player (7.5): the lyrics take the big cover's place, and only
 * its place. */
static inline top_mode top_mode_with_lyrics(top_mode mode, bool lyrics)
{
	return lyrics && mode == TOP_ART_BIG ? TOP_LYRICS : mode;
}

/* Settings' top screen by where it is: the account on the root, the
 * manager's card with the manager, the versions on the Updates page, the
 * page's panel anywhere else. */
static inline top_mode top_mode_in_settings(top_mode mode,
                                            top_settings_level level)
{
	if (mode != TOP_ABOUT)
		return mode;
	return level == TOP_SETTINGS_MANAGER ? TOP_DOWNLOADS
	     : level == TOP_SETTINGS_UPDATES ? TOP_UPDATES
	     : level == TOP_SETTINGS_PAGE ? TOP_SETTINGS : TOP_ABOUT;
}

/* The strip of kinds (STYLES.md 5.17): on Search, with the list of
 * results on screen and no detail open over it. Searching, failed, empty
 * or idle, the top screen is the usual one. */
static inline bool top_shows_strip(app_tab tab, bool detail_open,
                                   bool results_list)
{
	return tab == TAB_SEARCH && !detail_open && results_list;
}

/* The mini player (STYLES.md 5.18): with music on, over a detail's card or
 * a preview, the downloads manager and Settings' pages. The card and the
 * big cover already show the track; the logo means nothing plays;
 * Settings' account and credits leave no corner free; an artist's whole
 * biography (`page`) is a page of text to read, left alone. */
static inline bool top_shows_mini(top_mode mode, player_phase phase,
                                  bool page)
{
	return top_music_on(phase) &&
	       (((mode == TOP_DETAIL || mode == TOP_UPDATES) && !page) ||
	        mode == TOP_DOWNLOADS || mode == TOP_SETTINGS);
}

/* The spinner, centred over whatever the top screen shows, on any tab:
 * while a track loads or plays and nothing of its audio has downloaded
 * yet. A finished track counts as fully downloaded. */
static inline bool top_shows_spinner(player_phase phase,
                                     unsigned download_pct)
{
	return (phase == PLAYER_PHASE_LOADING ||
	        phase == PLAYER_PHASE_PLAYING) && download_pct == 0;
}

#endif
