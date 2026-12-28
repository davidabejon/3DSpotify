/* The latest release of 3DSpotify, from GitHub's REST API: one
 * unauthenticated GET of /repos/<owner>/<repo>/releases/latest, which
 * leaves out drafts and pre-releases.
 *
 * Unauthenticated, GitHub allows 60 requests an hour per address: the app
 * asks once per run, and again only when the user does. Nothing about the
 * user is sent, only the app's name and version as the User-Agent. */
#ifndef UPDATE3DS_H
#define UPDATE3DS_H

#include "update_logic.h"

#include <stddef.h>

#define UPDATE_HOST "api.github.com"
#define UPDATE_PATH "/repos/davidabejon/3DSpotify/releases/latest"

typedef enum {
	UPDATE_FETCH_OK = 0,
	UPDATE_FETCH_NONE,      /* the repository has no release yet (404) */
	UPDATE_FETCH_LIMITED,   /* rate-limited (403, 429) */
	UPDATE_FETCH_ERR        /* no answer, or one that could not be read */
} update_fetch_result;

/* Blocking: a TLS round trip and the parse, so it belongs on a worker
 * thread. On UPDATE_FETCH_OK fills `out`'s tag, date and plain notes
 * (update_notes_plain); its state and serial are the caller's. */
update_fetch_result update_fetch_latest(update_status *out, char *err,
                                        size_t errlen);

#endif
