/* Syncing every downloaded playlist on start (Settings, off by default):
 * which collections the sweep looks at, and which it syncs. Pure C with no
 * 3DS headers, tested in tests/native_logic_test.c.
 *
 * The sweep (details.h) takes the playlists of the index once, Liked Songs
 * included, never albums (they do not change); asks the service for each
 * list in turn, as a check on opening one does (sync_logic.h); and syncs
 * those that differ, deletions included, as the Sync button would. */
#ifndef AUTOSYNC_LOGIC_H
#define AUTOSYNC_LOGIC_H

#include "downloads_logic.h"
#include "sync_logic.h"

#include <stdbool.h>
#include <stdio.h>

/* The playlists of the index, in its order, up to `max`. Returns how many
 * went to `out`. */
static inline int autosync_list(const dl_index *idx, char (*out)[SP_URI_MAX],
                                int max)
{
	int n = 0;
	for (int i = 0; idx && i < idx->coll_count && n < max; i++) {
		const dl_collection *c = &idx->colls[i];
		if (c->kind != DL_COLL_PLAYLIST || !c->uri[0])
			continue;
		snprintf(out[n], SP_URI_MAX, "%s", c->uri);
		n++;
	}
	return n;
}

/* Whether a playlist is to be checked now, from downloads_collection_state:
 * still in the index, not waiting to be resolved and with nothing queued
 * (the detail shows "Downloading", not "Sync", then). */
static inline bool autosync_checkable(bool known, bool pending, int waiting)
{
	return known && !pending && waiting == 0;
}

/* Whether a checked playlist wants a sync: tracks to bring or to delete,
 * or tracks that failed (`done` of `count` on the card). A diff that could
 * not be made (-1) does not. */
static inline bool autosync_needed(sync_diff d, int done, int count)
{
	return d.missing > 0 || d.extra > 0 || done < count;
}

#endif
