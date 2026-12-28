/* The queue: a page of the Playing tab (docs/STYLES.md 7.16), opened from
 * "3 of 24" or with Y, B back to the player.
 *
 * Bottom screen: a header naming what is queued, with a back button, and
 * under it the whole queue in the order it plays, one row per track
 * (track_list.h), the one playing marked; it opens with that one first. A,
 * or a tap on the focused row, plays the focused track; X takes it out of
 * the queue, asked twice. The list may grow or change while open: the focus
 * stays on its track, and that row where it was.
 *
 * Top screen: the focused row's card (view_queue_preview).
 *
 * It owns no queue: main.c passes it in and does what the actions say. Main
 * thread only. */
#ifndef VIEW_QUEUE_H
#define VIEW_QUEUE_H

#include "details.h"
#include "lang.h"
#include "queue_logic.h"
#include "spclient.h"

#include <3ds.h>

#include <stdbool.h>

typedef struct {
	const sp_track *tracks;   /* main.c's arrays, which never move */
	const int *order;         /* the indexes into `tracks`, as they play */
	int count;
	int current;              /* the position playing */
	const queue_origin *origin;
	/* The header's marks: the queue was shuffled, and how it repeats. */
	bool shuffled;
	queue_repeat repeat;
	bool adding;              /* a radio's next tracks are on their way */
} queue_info;

typedef enum {
	QUEUE_VIEW_NONE,
	/* Play, or remove, view_queue_track(). */
	QUEUE_VIEW_PLAY,
	QUEUE_VIEW_REMOVE,
	/* B: back to the player. */
	QUEUE_VIEW_BACK,
	/* SELECT: switch the language. */
	QUEUE_VIEW_LANGUAGE
} queue_view_action;

/* After ui_init and icons_init. */
bool view_queue_init(void);
void view_queue_exit(void);

/* The page was just opened: the next view_queue_set starts it at the track
 * playing. */
void view_queue_open(void);
/* Coming back to the tab: no press or drag carries over. */
void view_queue_enter(void);

/* The queue now. Before view_queue_update and view_queue_dirty. */
void view_queue_set(const queue_info *info);

/* Once per frame, after hidScanInput. START and the tabs stay with the
 * caller. */
queue_view_action view_queue_update(u32 down);

/* The track (an index into queue_info.tracks) of the last PLAY or REMOVE
 * returned. */
int view_queue_track(void);

/* The focused row's card for the top screen (STYLES.md 7.12), or NULL,
 * which it is on the track playing. */
const detail_doc *view_queue_preview(void);

/* A bubble over the queue for a moment (view_player_notice). */
void view_queue_notice(str_id text, bool ok);

bool view_queue_dirty(void);
void view_queue_draw_bottom(void);

#endif
