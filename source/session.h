/* The signed-in session: its tokens, the start-up that signs in (in a
 * worker), reconnecting from the tabs, renewing the library token, and the
 * access point logins the player and the downloads share. The calls are
 * for the main thread, open_playback_ap for workers. */
#ifndef SESSION_H
#define SESSION_H

#include "ap3ds.h"
#include "lang.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

/* The session start-up's, the token renewal's and a track's preparation:
 * each logs in over TLS. */
#define SESSION_STACK (64 * 1024)

typedef struct {
	char host[128];
	char library_token[1024];
	time_t library_expires_at;
	/* What login5 traded for it, and trades again to renew it
	 * (library_token_poll). In memory only. */
	uint8_t reusable[320];
	size_t reusable_len;
	/* Which sign-in this is: a renewal started for an earlier one must not
	 * write into it. */
	unsigned epoch;
	/* The canonical username, which the playlist paths name. Not a secret,
	 * but personal: never logged, and drawn only on the Settings top
	 * screen, the user's own (top_about.h). */
	char username[128];
	char oauth_token[1280];
	char refresh_token[512];
	time_t oauth_expires_at;
	ap_candidate ap_candidates[AP_MAX_CANDIDATES];
	int ap_candidate_count;
	/* False when the app runs on its downloads alone: the start-up could
	 * not reach Spotify, so `host` and the tokens are empty and `username`
	 * comes from the config. */
	bool online;
} spotify_session;

typedef struct {
	/* An id rather than text so the screen follows a language switch. */
	str_id category;
	char detail[256];
	/* No answer came at all: the network failed, not the account
	 * (login_error_allows_offline). */
	bool transport;
} startup_error;

typedef enum {
	LOGIN_READY,    /* *session is up */
	LOGIN_FAILED,   /* *error says why */
	LOGIN_QUIT,     /* the app is closing */
	LOGIN_OFFLINE   /* no connection: the tabs run on the downloads */
} login_result;

typedef enum {
	RECONNECT_NONE,      /* nothing new */
	RECONNECT_ONLINE,    /* connected: the session is up, music went on */
	RECONNECT_OFFLINE,   /* still no network */
	RECONNECT_RESTART    /* the account said no: the full start-up */
} reconnect_result;

/* Before any worker. */
void session_locks_init(void);
/* A copy of the library token, for a worker: the main thread replaces it
 * when it renews it. */
void session_copy_library_token(const spotify_session *session,
                                char out[sizeof(((spotify_session *)0)->library_token)]);
/* The OAuth token into `out` if it is still good; renewing it is the
 * player's business. */
bool session_oauth_fresh(spotify_session *session, char *out, size_t size);
void session_set_offline(spotify_session *session);

/* Worker threads: an access point session for the track key. */
ap_session *open_playback_ap(spotify_session *session, char *error,
                             size_t error_size);
/* The session the downloads log in with, while the tabs are open. */
extern spotify_session *downloads_session;
ap_session *downloads_open_ap(char *error, size_t error_size);

/* Once per frame with the tabs; then as they end, with the TLS abort on. */
void library_token_poll(spotify_session *session);
void library_token_stop(void);
/* The connection is back: due again at once. */
void library_token_reset(void);

login_result run_login(bool force_pair, spotify_session *session,
                       startup_error *error);
bool reconnect_running(void);
void reconnect_start(void);
reconnect_result reconnect_poll(spotify_session *session);
void reconnect_stop(void);

bool credential_stored(void);
bool wifi_down(void);
void offline_session(spotify_session *session);

#endif
