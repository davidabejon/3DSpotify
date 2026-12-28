#include "lyrics_feed.h"

#include "worker_priority.h"

#include <3ds.h>

#include <stdio.h>
#include <string.h>

#define LYRICS_STACK (32 * 1024)

/* About 83 KB: a global, never on a stack. The worker writes it, so it is
 * read only with no worker running for it (`doc_uri`). */
static lyrics_doc doc;
static char doc_uri[sizeof(((sp_track *)0)->uri)];
static unsigned serial;

/* The track on the player, and where its lyrics are. */
static char uri[sizeof(doc_uri)];
static lyrics_state state = LYRICS_IDLE;

/* The lookup in flight: its own copy of what it sends. */
static struct {
	Thread thread;
	volatile bool done;
	char uri[sizeof(doc_uri)];
	char name[sizeof(((sp_track *)0)->name)];
	char artist[sizeof(((sp_track *)0)->artist)];
	char album[sizeof(((sp_track *)0)->album)];
	long duration_ms;
	lyrics_result result;
} job;

static void worker(void *arg)
{
	(void)arg;
	char error[128];
	job.result = lyrics_fetch(job.name, job.artist, job.album,
	                          job.duration_ms, &doc, error, sizeof(error));
	__sync_synchronize();
	job.done = true;
}

static void join(void)
{
	threadJoin(job.thread, U64_MAX);
	threadFree(job.thread);
	job.thread = NULL;
}

/* Takes a finished lookup; another track's lyrics are kept, its miss is
 * not. */
static void reap(void)
{
	if (!job.thread || !job.done)
		return;
	__sync_synchronize();
	join();
	if (job.result == LYR_OK) {
		snprintf(doc_uri, sizeof(doc_uri), "%s", job.uri);
		serial++;
	}
	if (strcmp(job.uri, uri) == 0)
		state = job.result == LYR_OK ? LYRICS_READY
		      : job.result == LYR_NONE ? LYRICS_NONE : LYRICS_ERROR;
}

static void start(const sp_track *track)
{
	snprintf(job.uri, sizeof(job.uri), "%s", track->uri);
	snprintf(job.name, sizeof(job.name), "%s", track->name);
	snprintf(job.artist, sizeof(job.artist), "%s", track->artist);
	snprintf(job.album, sizeof(job.album), "%s", track->album);
	job.duration_ms = track->duration_ms;
	job.done = false;
	doc_uri[0] = '\0';
	job.thread = threadCreate(worker, NULL, LYRICS_STACK,
	                          background_priority(), -2, false);
	state = job.thread ? LYRICS_SEARCHING : LYRICS_ERROR;
}

void lyrics_feed_tick(const sp_track *track, bool may_ask)
{
	reap();
	if (!track || !track->uri[0]) {
		uri[0] = '\0';
		state = LYRICS_IDLE;
		return;
	}
	if (strcmp(track->uri, uri) != 0) {
		snprintf(uri, sizeof(uri), "%s", track->uri);
		if (doc_uri[0] && strcmp(doc_uri, uri) == 0)
			state = LYRICS_READY;
		else if (job.thread && strcmp(job.uri, uri) == 0)
			state = LYRICS_SEARCHING;
		else
			state = LYRICS_WAITING;
	}
	/* One at a time: a skipped track's lookup ends before the next. */
	if (state == LYRICS_WAITING && may_ask && !job.thread)
		start(track);
}

lyrics_state lyrics_feed_state(void)
{
	return state;
}

const lyrics_doc *lyrics_feed_doc(void)
{
	return state == LYRICS_READY ? &doc : NULL;
}

unsigned lyrics_feed_serial(void)
{
	return serial;
}

void lyrics_feed_stop(void)
{
	if (job.thread)
		join();
	uri[0] = '\0';
	state = LYRICS_IDLE;
}
