/* A downloaded album or playlist against what it holds now on the service:
 * how many of its tracks the copy on the card lacks, and how many it keeps
 * that the list no longer has. Pure C with no 3DS headers, tested in
 * tests/native_logic_test.c.
 *
 * Tracks are compared as sets of gids, never as totals: a track removed
 * and another added leave the same total; the service's total counts
 * episodes and local files, which are never downloaded; and a track the
 * service would not name never reaches the index. Those, and the ones the
 * user deleted from the download, are the collection's exclusions
 * (downloads_logic.h): they never count as missing. */
#ifndef SYNC_LOGIC_H
#define SYNC_LOGIC_H

#include "downloads_logic.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
	int missing;   /* on the service, not on the card nor left out */
	int extra;     /* on the card, no longer on the service */
} sync_diff;

/* Where the check of a downloaded collection is (details.h). */
typedef enum {
	SYNC_NONE,      /* not asked for: not downloaded, or offline */
	SYNC_WAITING,   /* asked for, waiting for the worker */
	SYNC_RUNNING,
	SYNC_DONE,      /* the diff is known */
	SYNC_FAILED     /* the list did not come: it can be asked again */
} sync_state;

/* A check this recent is reused when the same collection opens again. */
#define SYNC_FRESH_MS 60000

static inline int sync_gid_cmp(const void *a, const void *b)
{
	return memcmp(a, b, 16);
}

static inline bool sync_sorted_has(const uint8_t (*set)[16], int n,
                                   const uint8_t gid[16])
{
	return n > 0 && bsearch(gid, set, (size_t)n, 16, sync_gid_cmp) != NULL;
}

/* `remote`: the list on the service, in its order (duplicates count once);
 * `local`: the collection's tracks on the card; `excl`: its exclusions.
 * Sorted copies go in `scratch`, which needs room for nr + nl + ne, and
 * the lookups are binary searches: 500 against 500 is n log n, not n * m,
 * on this console. Both counts are -1 when `scratch` is too small. */
static inline sync_diff sync_compare(const uint8_t (*remote)[16], int nr,
                                     const uint8_t (*local)[16], int nl,
                                     const uint8_t (*excl)[16], int ne,
                                     uint8_t (*scratch)[16], int scratch_max)
{
	sync_diff d = { 0, 0 };
	if (nr < 0 || nl < 0 || ne < 0 || nr + nl + ne > scratch_max) {
		d.missing = d.extra = -1;
		return d;
	}
	uint8_t (*known)[16] = scratch;
	uint8_t (*listed)[16] = scratch + nl + ne;
	if (nl > 0)
		memcpy(known, local, (size_t)nl * 16);
	if (ne > 0)
		memcpy(known + nl, excl, (size_t)ne * 16);
	if (nr > 0)
		memcpy(listed, remote, (size_t)nr * 16);
	if (nl + ne > 1)
		qsort(known, (size_t)(nl + ne), 16, sync_gid_cmp);
	if (nr > 1)
		qsort(listed, (size_t)nr, 16, sync_gid_cmp);
	for (int i = 0; i < nr; i++) {
		if (i > 0 && memcmp(listed[i], listed[i - 1], 16) == 0)
			continue;
		if (!sync_sorted_has((const uint8_t (*)[16])known, nl + ne,
		                     listed[i]))
			d.missing++;
	}
	for (int i = 0; i < nl; i++)
		if (!sync_sorted_has((const uint8_t (*)[16])listed, nr, local[i]))
			d.extra++;
	return d;
}

/* ------------------------------------------------ the buttons over a list
 *
 * What the buttons over an album's or playlist's list say (STYLES.md
 * 7.11). Not in the index: one button, "Download playlist" (or album),
 * or, while its first download is resolved into tracks, "Preparing the
 * download...". In the index: two, the left one below and "Delete" on the
 * right, which is always enabled and deletes (or cancels) it whole. */
typedef enum {
	DL_HEAD_DOWNLOAD,     /* one, full width: download it */
	DL_HEAD_WAITING,      /* one: its first download being resolved */
	DL_HEAD_TWO           /* two: `left` and Delete */
} dl_head_layout;

typedef enum {
	DL_LEFT_PREPARING,    /* "Preparing...": resolved again (a sync) */
	DL_LEFT_PROGRESS,     /* "Downloading 8 of 12" (a of b) */
	DL_LEFT_CHECKING,     /* "Checking...": its check is on its way */
	DL_LEFT_SYNC,         /* "Sync (+3 -1)" (a missing, b extra) */
	DL_LEFT_SYNCED,       /* "Up to date" */
	DL_LEFT_RECHECK,      /* "Sync": the check failed, A asks again */
	DL_LEFT_OFFLINE,      /* "Sync", with no connection to check */
	DL_LEFT_DONE          /* an album, never checked: "Downloaded" */
} dl_head_left;

typedef struct {
	dl_head_layout layout;
	dl_head_left   left;
	int            a, b;
	int            failed;   /* DL_LEFT_SYNC: tracks a sync queues again */
} dl_head;

/* `pending`, `known`, `done` of `count` and `waiting` (queued or
 * downloading) are downloads_collection_state's; `checkable`: a playlist,
 * not an album; `s`, `missing` and `extra`, details_sync's. For one in the
 * index: being resolved again first, then tracks waiting, then no
 * connection, then an album, then the check. Tracks that failed (done <
 * count with none waiting) want a sync too: it queues them again. */
static inline dl_head dl_collection_head(bool pending, bool known, int done,
                                         int count, int waiting,
                                         bool checkable, bool online,
                                         sync_state s, int missing, int extra)
{
	dl_head h = { DL_HEAD_TWO, DL_LEFT_SYNCED, 0, 0, 0 };
	if (!known) {
		h.layout = pending ? DL_HEAD_WAITING : DL_HEAD_DOWNLOAD;
		return h;
	}
	if (pending) {
		h.left = DL_LEFT_PREPARING;
	} else if (waiting > 0) {
		h.left = DL_LEFT_PROGRESS;
		h.a = done;
		h.b = count;
	} else if (!online) {
		h.left = DL_LEFT_OFFLINE;
	} else if (!checkable) {
		h.left = DL_LEFT_DONE;
	} else if (s == SYNC_FAILED) {
		h.left = DL_LEFT_RECHECK;
	} else if (s != SYNC_DONE) {
		h.left = DL_LEFT_CHECKING;
	} else if (missing > 0 || extra > 0 || done < count) {
		h.left = DL_LEFT_SYNC;
		h.a = missing;
		h.b = extra;
		h.failed = count - done;
	}
	return h;
}

/* Whether the left button acts: asking for a failed check again, or a
 * sync that would bring tracks (missing, or failed to download). */
static inline bool dl_head_left_enabled(const dl_head *h)
{
	if (h->layout != DL_HEAD_TWO)
		return false;
	return h->left == DL_LEFT_RECHECK ||
	       (h->left == DL_LEFT_SYNC && (h->a > 0 || h->failed > 0));
}

/* Collection `c`'s tracks as gids, in its order, up to `max`. Returns how
 * many it holds, which may be more than `max`. */
static inline int dl_collection_gids(const dl_index *idx, int c,
                                     uint8_t (*out)[16], int max)
{
	int n = 0;
	for (int i = 0; i < idx->ref_count; i++) {
		if (idx->refs[i].coll != c)
			continue;
		uint8_t gid[16];
		if (!dl_uri_gid(idx->tracks[idx->refs[i].track].uri, gid))
			continue;
		if (n < max)
			memcpy(out[n], gid, 16);
		n++;
	}
	return n;
}

/* Collection `c`'s exclusions as gids, up to `max`. Returns how many. */
static inline int dl_collection_excl_gids(const dl_index *idx, int c,
                                          uint8_t (*out)[16], int max)
{
	int n = 0;
	for (int i = 0; i < idx->excl_count; i++) {
		if (idx->excls[i].coll != c)
			continue;
		if (n < max)
			memcpy(out[n], idx->excls[i].gid, 16);
		n++;
	}
	return n;
}

/* What resolving collection `c` again need not name: its tracks and its
 * exclusions, as gids, sorted for sync_sorted_has, up to `max`. Returns
 * how many went to `out`. */
static inline int dl_collection_known(const dl_index *idx, int c,
                                      uint8_t (*out)[16], int max)
{
	int n = dl_collection_gids(idx, c, out, max);
	if (n > max)
		n = max;
	int ne = dl_collection_excl_gids(idx, c, out + n, max - n);
	n += ne < max - n ? ne : max - n;
	if (n > 1)
		qsort(out, (size_t)n, 16, sync_gid_cmp);
	return n;
}

#endif
