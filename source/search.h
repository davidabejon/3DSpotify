/* The search in flight: pathfinder, else the old way, in a worker; what it
 * found stays until the next one. Main thread only. */
#ifndef SEARCH_H
#define SEARCH_H

#include "details.h"
#include "search_results.h"
#include "session.h"
#include "spclient.h"
#include "view_results.h"

#include <stdbool.h>

#define SEARCH_LIMIT 24
#define SEARCH_QUERY_SIZE 96

typedef struct {
	char query[SEARCH_QUERY_SIZE];
	char host[128];
	char library_token[1024];
	sp_track tracks[SEARCH_LIMIT];
	int count;
	/* The other kinds (search_results.h). `offered`: what the source
	 * gives at all -- pathfinder every kind, the fallback no playlists.
	 * The best result is one of the four lists, or best_kind -1. */
	sp_track artists[SEARCH_ITEMS_MAX];
	sp_track albums[SEARCH_ITEMS_MAX];
	sp_track playlists[SEARCH_ITEMS_MAX];
	int kind_count[RESULT_KINDS];
	bool offered[RESULT_KINDS];
	int best_kind;
	int best_index;
	int result;
	char error[192];
} search_job;

/* Starts searching `query`: the Search tab shows it running. */
void search_start(const spotify_session *session, const char *query);
/* Once per frame: shows a finished search. */
void search_poll(void);
/* Asks the running search to end; false when there is none to ask. */
bool search_cancel(void);
/* Cancels it and waits for its request in flight. */
void search_stop(void);
bool search_running(void);
const search_job *search_found(void);
void search_forget(void);

#ifdef APP_DEBUG
/* One line in search_trace.log per artist detail that turns ready. */
void trace_artist(const detail_doc *d);
#endif

#endif
