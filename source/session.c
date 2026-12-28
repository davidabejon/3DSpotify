#include "session.h"

#include "app.h"
#include "cfg3ds.h"
#include "downloads.h"
#include "home_feed.h"
#include "http3ds.h"
#include "login5.h"
#include "login_logic.h"
#include "pair3ds.h"
#include "player.h"
#include "spclient.h"
#include "tls3ds.h"
#include "token_logic.h"
#include "view_login.h"
#include "worker.h"

#include <3ds.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Two workers may log in to an access point at once: the player's
 * preparation and the downloads' (downloads.h). The session's tokens and its
 * access point list are what they share with each other and with the main
 * thread. session_lock guards those fields and is never held across the
 * network, since the main thread takes it; oauth_lock, which it never takes,
 * lets one worker at a time renew the OAuth token. */
static LightLock session_lock;
static LightLock oauth_lock;

/* The OAuth token into `out` (the size of session->oauth_token), renewed if
 * it is about to expire. Workers only, under oauth_lock. */
static bool renew_oauth_token(spotify_session *session, char *out,
                              char *error, size_t error_size)
{
	char refresh[sizeof(session->refresh_token)];
	LightLock_Lock(&session_lock);
	bool fresh = session->oauth_token[0] &&
	             session->oauth_expires_at > time(NULL) + 60;
	if (fresh)
		memcpy(out, session->oauth_token, sizeof(session->oauth_token));
	unsigned epoch = session->epoch;
	memcpy(refresh, session->refresh_token, sizeof(refresh));
	LightLock_Unlock(&session_lock);
	if (fresh) {
		secure_clear(refresh, sizeof(refresh));
		return true;
	}
	if (!refresh[0]) {
		snprintf(error, error_size, "%s", tr(STR_ERR_NO_REFRESH_CREDENTIAL));
		return false;
	}

	spotify_tokens tokens;
	memset(&tokens, 0, sizeof(tokens));
	if (token_refresh(refresh, &tokens, error, error_size) != 0) {
		secure_clear(&tokens, sizeof(tokens));
		secure_clear(refresh, sizeof(refresh));
		return false;
	}
	if (!tokens.access_token[0]) {
		snprintf(error, error_size, "%s", tr(STR_ERR_NO_ACCESS_TOKEN));
		secure_clear(&tokens, sizeof(tokens));
		secure_clear(refresh, sizeof(refresh));
		return false;
	}
	bool rotated = tokens.refresh_token[0] &&
	               strcmp(tokens.refresh_token, refresh) != 0;
	secure_clear(refresh, sizeof(refresh));
	if (rotated &&
	    !cfg_save_refresh_token(tokens.refresh_token, tokens.scope)) {
		snprintf(error, error_size, "%s", tr(STR_ERR_SAVE_RENEWED_OAUTH));
		secure_clear(&tokens, sizeof(tokens));
		return false;
	}
	snprintf(out, sizeof(session->oauth_token), "%s", tokens.access_token);
	LightLock_Lock(&session_lock);
	if (session->epoch == epoch) {
		if (rotated)
			snprintf(session->refresh_token, sizeof(session->refresh_token),
			         "%s", tokens.refresh_token);
		memcpy(session->oauth_token, out, sizeof(session->oauth_token));
		session->oauth_expires_at = tokens.expires_at;
	}
	LightLock_Unlock(&session_lock);
	secure_clear(&tokens, sizeof(tokens));
	return true;
}

ap_session *open_playback_ap(spotify_session *session, char *error,
                                    size_t error_size)
{
	/* Off the stack of either worker: the token is 1.3 KB. */
	char *oauth = malloc(sizeof(session->oauth_token));
	if (!oauth) {
		snprintf(error, error_size, "%s", tr(STR_ERR_AP_SESSION));
		return NULL;
	}
	ap_candidate candidates[AP_MAX_CANDIDATES];
	LightLock_Lock(&oauth_lock);
	bool token_ok = renew_oauth_token(session, oauth, error, error_size);
	LightLock_Unlock(&oauth_lock);
	LightLock_Lock(&session_lock);
	int count = session->ap_candidate_count;
	bool had_candidates = count > 0;
	if (count > 0)
		memcpy(candidates, session->ap_candidates,
		       (size_t)count * sizeof(candidates[0]));
	LightLock_Unlock(&session_lock);
	if (!token_ok) {
		free(oauth);
		return NULL;
	}
	if (count < 1)
		count = ap_resolve_list(candidates, AP_MAX_CANDIDATES,
		                        error, error_size);
	if (count < 1) {
		secure_clear(oauth, sizeof(session->oauth_token));
		free(oauth);
		return NULL;
	}

	char device_id[64];
	ap_device_id(device_id, sizeof(device_id));
	ap_info info;
	memset(&info, 0, sizeof(info));
	int tried = 0;
	ap_session *ap = ap_login_any(candidates, count, oauth, device_id, &info,
	                              &tried, error, error_size);
	if (!ap && info.login_error == 0 && had_candidates) {
		count = ap_resolve_list(candidates, AP_MAX_CANDIDATES,
		                        error, error_size);
		if (count > 0) {
			memset(&info, 0, sizeof(info));
			ap = ap_login_any(candidates, count, oauth, device_id, &info,
			                  &tried, error, error_size);
			if (ap) {
				LightLock_Lock(&session_lock);
				memcpy(session->ap_candidates, candidates,
				       (size_t)count * sizeof(candidates[0]));
				session->ap_candidate_count = count;
				LightLock_Unlock(&session_lock);
			}
		}
	}
	secure_clear(oauth, sizeof(session->oauth_token));
	free(oauth);
	secure_clear(device_id, sizeof(device_id));
	secure_clear(&info, sizeof(info));
	if (!ap && !error[0])
		snprintf(error, error_size, "%s", tr(STR_ERR_AP_SESSION));
	return ap;
}

/* The session the downloads log in with, while the tabs are open. */
spotify_session *downloads_session;

ap_session *downloads_open_ap(char *error, size_t error_size)
{
	return open_playback_ap(downloads_session, error, error_size);
}

void session_locks_init(void)
{
	LightLock_Init(&session_lock);
	LightLock_Init(&oauth_lock);
}

void session_copy_library_token(const spotify_session *session,
                                char out[sizeof(((spotify_session *)0)->library_token)])
{
	LightLock_Lock(&session_lock);
	memcpy(out, session->library_token, sizeof(session->library_token));
	LightLock_Unlock(&session_lock);
}

bool session_oauth_fresh(spotify_session *session, char *out, size_t size)
{
	LightLock_Lock(&session_lock);
	bool fresh = session->oauth_token[0] &&
	             session->oauth_expires_at > time(NULL) + 60;
	if (fresh)
		snprintf(out, size, "%s", session->oauth_token);
	LightLock_Unlock(&session_lock);
	return fresh;
}

void session_set_offline(spotify_session *session)
{
	LightLock_Lock(&session_lock);
	session->online = false;
	LightLock_Unlock(&session_lock);
}

/* --- Renewing the library token ------------------------------------------
 *
 * login5's token lasts about an hour. A worker trades the reusable
 * credential for a new one before then, or after a 401, and the main thread
 * installs it: it is the only writer of session->library_token, so what it
 * reads itself needs no lock. */

typedef struct {
	/* In. */
	char username[128];
	uint8_t reusable[320];
	size_t reusable_len;
	unsigned epoch;                 /* the sign-in it renews */
	/* Out. */
	login5_token token;
	int rc;
	char error[160];
} renew_job;

static renew_job renewal;
static worker renewal_task;
static uint64_t renewal_retry_at;
static bool renewal_rejected;

static void renewal_worker(void *arg)
{
	renew_job *job = arg;
	char device_id[64];
	ap_device_id(device_id, sizeof(device_id));
	job->rc = login5_from_credentials(job->username, job->reusable,
	                                  job->reusable_len, device_id,
	                                  &job->token, job->error,
	                                  sizeof(job->error));
	secure_clear(device_id, sizeof(device_id));
}

/* Once per frame with the tabs. */
void library_token_poll(spotify_session *session)
{
	if (http_take_rejected())
		renewal_rejected = true;
	if (worker_running(&renewal_task)) {
		if (!worker_poll(&renewal_task))
			return;
		if (renewal.rc == 0 && net_online &&
		    renewal.epoch == session->epoch) {
			LightLock_Lock(&session_lock);
			snprintf(session->library_token, sizeof(session->library_token),
			         "%.*s", (int)sizeof(session->library_token) - 1,
			         renewal.token.access_token);
			session->library_expires_at = renewal.token.expires_at;
			if (renewal.token.stored_len) {
				memcpy(session->reusable, renewal.token.stored,
				       renewal.token.stored_len);
				session->reusable_len = renewal.token.stored_len;
			}
			LightLock_Unlock(&session_lock);
			http_watch_bearer(session->library_token);
			renewal_rejected = false;
			downloads_set_token(session->library_token);
			home_feed_retry(session->host, session->library_token,
			                session->username);
		}
		secure_clear(&renewal, sizeof(renewal));
		return;
	}
	/* Not while a track prepares (STYLES.md 9). */
	if (!net_online || !session->reusable_len || player_preparing())
		return;
	uint64_t now = osGetTime();
	if (!token_renew_due(time(NULL), session->library_expires_at,
	                     renewal_rejected, now, renewal_retry_at))
		return;
	renewal_retry_at = now + TOKEN_RENEW_RETRY_MS;
	secure_clear(&renewal, sizeof(renewal));
	memcpy(renewal.username, session->username, sizeof(renewal.username));
	memcpy(renewal.reusable, session->reusable, session->reusable_len);
	renewal.reusable_len = session->reusable_len;
	renewal.epoch = session->epoch;
	/* The stack of the sign-in, which makes the same request. */
	if (!worker_start(&renewal_task, renewal_worker, &renewal,
	                  SESSION_STACK))
		secure_clear(&renewal, sizeof(renewal));
}

/* Leaving the tabs, with the TLS abort on. */
void library_token_stop(void)
{
	worker_join(&renewal_task);
	secure_clear(&renewal, sizeof(renewal));
	http_watch_bearer(NULL);
	renewal_retry_at = 0;
	renewal_rejected = false;
}

void library_token_reset(void)
{
	renewal_retry_at = 0;
	renewal_rejected = false;
}

/* --- Session start-up ---------------------------------------------------- */

/* The start-up runs in a worker so the main thread keeps drawing and reading
 * the buttons while it blocks in TLS handshakes for seconds at a time. The
 * worker never touches the screens: it publishes how far it got, and the
 * main thread draws that. One at a time; global, never on a stack, because
 * the worker holds its address. */
typedef struct {
	bool force_pair;                /* in: skip the stored credential */
	bool no_pair;                   /* in: a dead credential fails instead
	                                 * of pairing (no screen to pair on) */
	spotify_session *session;       /* out, filled on success */
	volatile str_id stage;          /* what it is doing now */
	volatile bool pairing;          /* a code is on screen, being polled */
	volatile bool paired;           /* pairing ran: one more step */
	volatile bool reason_expired;   /* pairing because the credential died */
	bool ok;
	startup_error error;
	/* What the pairing screen shows, copied under `lock`. Never the
	 * device code, which is secret. */
	LightLock lock;
	char user_code[16];
	char verification_uri[128];
	char qr_url[192];
	bool offline;                   /* the last poll did not reach Spotify */
	worker task;                    /* aborted: give up */
} session_job;

/* A consistent copy of the pairing data, for drawing. */
typedef struct {
	bool reason_expired;
	bool offline;
	char user_code[16];
	char verification_uri[128];
	char qr_url[192];
} pair_view;

static session_job login;
/* The worker's large locals, off its stack and cleared after each use. */
static spotify_tokens login_tokens;
static pair_request login_request;
static ap_info login_ap;
static login5_token login_library;
static ap_candidate login_candidates[AP_MAX_CANDIDATES];
static char login_stored[512];
#define SESSION_SLICE_MS 100

static void session_stage(str_id stage)
{
	__sync_synchronize();
	login.stage = stage;
}

static void pair_publish(const pair_request *req, bool offline)
{
	LightLock_Lock(&login.lock);
	snprintf(login.user_code, sizeof(login.user_code), "%s", req->user_code);
	snprintf(login.verification_uri, sizeof(login.verification_uri), "%s",
	         req->verification_uri);
	login_qr_url(req->verification_uri, req->verification_uri_complete,
	             req->user_code, login.qr_url, sizeof(login.qr_url));
	login.offline = offline;
	LightLock_Unlock(&login.lock);
}

static void pair_snapshot(pair_view *out)
{
	LightLock_Lock(&login.lock);
	out->reason_expired = login.reason_expired;
	out->offline = login.offline;
	memcpy(out->user_code, login.user_code, sizeof(out->user_code));
	memcpy(out->verification_uri, login.verification_uri,
	       sizeof(out->verification_uri));
	memcpy(out->qr_url, login.qr_url, sizeof(out->qr_url));
	LightLock_Unlock(&login.lock);
}

/* Waits `seconds` in slices, so a cancel is seen within one. True when it
 * was cancelled. */
static bool session_wait(int seconds)
{
	for (int ms = 0; ms < seconds * 1000 && !login.task.stop;
	     ms += SESSION_SLICE_MS)
		svcSleepThread((s64)SESSION_SLICE_MS * 1000000LL);
	return login.task.stop;
}

static void pair_cancelled(startup_error *error)
{
	error->category = STR_CAT_PAIR_CANCELLED;
	snprintf(error->detail, sizeof(error->detail), "%s",
	         tr(STR_PAIR_CREDENTIALS_UNCHANGED));
}

/* Worker thread. */
static bool pair_account(spotify_tokens *tokens, startup_error *error)
{
	pair_request *req = &login_request;
	char detail[192] = {0};
	session_stage(STR_PAIR_REQUESTING);
	if (pair_begin(req, detail, sizeof(detail)) != 0) {
		error->category = STR_CAT_PAIRING;
		snprintf(error->detail, sizeof(error->detail), "%s", detail);
		secure_clear(req, sizeof(*req));
		return false;
	}

	int interval = req->interval_s > 0 ? req->interval_s : 5;
	time_t deadline = time(NULL) + req->expires_in_s;
	pair_publish(req, false);
	__sync_synchronize();
	login.pairing = true;
	bool ok = false;
	for (;;) {
		if (session_wait(interval)) {
			pair_cancelled(error);
			break;
		}
		if (time(NULL) >= deadline) {
			error->category = STR_CAT_PAIR_EXPIRED;
			snprintf(error->detail, sizeof(error->detail), "%s",
			         tr(STR_PAIR_RETRY_NEW_CODE));
			break;
		}

		detail[0] = '\0';
		pair_status result = pair_poll(req, tokens, detail, sizeof(detail));
		/* A cancel wins even over an approval that raced it: nothing is
		 * saved, and the stored credential stays as it was. */
		if (login.task.stop) {
			secure_clear(tokens, sizeof(*tokens));
			pair_cancelled(error);
			break;
		}
		/* Still pending: with a detail, the poll never reached Spotify
		 * (pair_poll keeps the code good and says why). */
		if (result == PAIR_PENDING) {
			pair_publish(req, detail[0] != '\0');
			continue;
		}
		if (result == PAIR_SLOW_DOWN) {
			interval += 5;
			pair_publish(req, false);
			continue;
		}
		login.pairing = false;
		if (result == PAIR_OK) {
			login.paired = true;
			if (!tokens->refresh_token[0] ||
			    !cfg_save_refresh_token(tokens->refresh_token, tokens->scope)) {
				error->category = STR_CAT_SAVE_CREDENTIALS;
				snprintf(error->detail, sizeof(error->detail), "%s",
				         tr(STR_CHECK_SD_SPACE));
				secure_clear(tokens, sizeof(*tokens));
				break;
			}
			ok = true;
			break;
		}

		error->category = result == PAIR_DENIED
		                  ? STR_CAT_PAIR_DENIED
		                  : result == PAIR_EXPIRED
		                    ? STR_CAT_PAIR_EXPIRED
		                    : STR_CAT_PAIR_FAILED;
		snprintf(error->detail, sizeof(error->detail), "%s",
		         detail[0] ? detail : tr(STR_NO_VALID_RESPONSE));
		secure_clear(tokens, sizeof(*tokens));
		break;
	}
	login.pairing = false;
	secure_clear(req, sizeof(*req));
	return ok;
}

/* Worker thread. */
static bool resolve_and_login(spotify_tokens *tokens, startup_error *error,
                              spotify_session *session)
{
	char detail[192] = {0};
	char device_id[64];
	ap_device_id(device_id, sizeof(device_id));

	ap_candidate *candidates = login_candidates;
	session_stage(STR_AP_SEARCHING);
	int count = ap_resolve_list(candidates, AP_MAX_CANDIDATES,
	                            detail, sizeof(detail));
	if (count < 1) {
		error->category = STR_CAT_AP_RESOLVE;
		snprintf(error->detail, sizeof(error->detail),
		         tr(STR_CHECK_NETWORK_FMT), detail);
		secure_clear(tokens, sizeof(*tokens));
		return false;
	}

	ap_info *info = &login_ap;
	memset(info, 0, sizeof(*info));
	int tried = 0;
	session_stage(STR_AP_AUTHENTICATING);
	ap_session *ap = ap_login_any(candidates, count, tokens->access_token,
	                              device_id, info, &tried,
	                              detail, sizeof(detail));
	if (ap) {
		snprintf(session->oauth_token, sizeof(session->oauth_token), "%s",
		         tokens->access_token);
		snprintf(session->refresh_token, sizeof(session->refresh_token), "%s",
		         tokens->refresh_token);
		session->oauth_expires_at = tokens->expires_at;
		memcpy(session->ap_candidates, candidates,
		       (size_t)count * sizeof(candidates[0]));
		session->ap_candidate_count = count;
	}
	secure_clear(tokens, sizeof(*tokens));
	if (!ap) {
		error->category = info->login_error
		                  ? STR_CAT_AP_REJECTED
		                  : STR_CAT_AP_CONNECT;
		if (info->login_error)
			snprintf(error->detail, sizeof(error->detail),
			         tr(STR_ERROR_CODE_FMT),
			         ap_login_error_text(info->login_error),
			         info->login_error);
		else
			snprintf(error->detail, sizeof(error->detail), "%s",
			         detail[0] ? detail : tr(STR_NO_AP_RESPONDED));
		secure_clear(info, sizeof(*info));
		return false;
	}

	login5_token *library = &login_library;
	session_stage(STR_LIBRARY_OPENING);
	int rc = login5_from_credentials(info->username, info->reusable,
	                                 info->reusable_len, device_id,
	                                 library, detail, sizeof(detail));
	error->transport = rc == LOGIN5_ERR_TRANSPORT;
	snprintf(session->username, sizeof(session->username), "%.*s",
	         (int)sizeof(session->username) - 1, info->username);
	/* login5 may hand back a fresh one, which replaces the AP's. */
	_Static_assert(sizeof(session->reusable) >= sizeof(info->reusable) &&
	               sizeof(session->reusable) >= sizeof(library->stored),
	               "either credential fits the session");
	if (rc == 0 && library->stored_len) {
		memcpy(session->reusable, library->stored, library->stored_len);
		session->reusable_len = library->stored_len;
	} else if (rc == 0) {
		memcpy(session->reusable, info->reusable, info->reusable_len);
		session->reusable_len = info->reusable_len;
	}
	ap_close(ap);
	secure_clear(info, sizeof(*info));
	secure_clear(device_id, sizeof(device_id));
	if (rc != 0) {
		error->category = strstr(detail, "login5 refused:")
		                  ? STR_CAT_LOGIN_REFUSED
		                  : STR_CAT_LOGIN_FAILED;
		snprintf(error->detail, sizeof(error->detail), "%s", detail);
		secure_clear(library, sizeof(*library));
		return false;
	}

	detail[0] = '\0';
	session_stage(STR_SERVER_RESOLVING);
	rc = sp_resolve(session->host, sizeof(session->host),
	                 detail, sizeof(detail));
	if (rc != 0 || !session->host[0]) {
		error->category = STR_CAT_SERVER_RESOLVE;
		snprintf(error->detail, sizeof(error->detail), "%s",
		         detail[0] ? detail : tr(STR_INVALID_SERVER_RESPONSE));
		secure_clear(library, sizeof(*library));
		return false;
	}
	/* Both are 1024 bytes; the bound only tells GCC so, now that the token
	 * is a global it cannot see the end of. */
	snprintf(session->library_token, sizeof(session->library_token), "%.*s",
	         (int)sizeof(session->library_token) - 1, library->access_token);
	session->library_expires_at = library->expires_at;
	secure_clear(library, sizeof(*library));
	return true;
}

/* Worker thread. */
static bool start_session(bool force_pair, startup_error *error,
                          spotify_session *session)
{
	char *stored = login_stored;
	size_t stored_size = sizeof(login_stored);
	spotify_tokens *tokens = &login_tokens;
	memset(stored, 0, stored_size);
	memset(tokens, 0, sizeof(*tokens));

	if (force_pair || !cfg_load_refresh_token(stored, stored_size)) {
		secure_clear(stored, stored_size);
		if (!pair_account(tokens, error))
			return false;
		return resolve_and_login(tokens, error, session);
	}

	char detail[192] = {0};
	session_stage(STR_CREDENTIAL_RENEWING);
	int renewed = token_refresh(stored, tokens, detail, sizeof(detail));
	error->transport = renewed == TOKEN_ERR_TRANSPORT;
	if (renewed != 0) {
		secure_clear(stored, stored_size);
		secure_clear(tokens, sizeof(*tokens));
		if (strstr(detail, "invalid_grant") && !login.no_pair) {
			/* Straight to pairing; the pairing screen says why. */
			login.reason_expired = true;
			if (!pair_account(tokens, error))
				return false;
			return resolve_and_login(tokens, error, session);
		}
		error->category = STR_CAT_OAUTH_RENEW;
		snprintf(error->detail, sizeof(error->detail), "%s",
		         detail[0] ? detail : tr(STR_NO_VALID_RESPONSE));
		return false;
	}

	if (tokens->refresh_token[0] &&
	    strcmp(tokens->refresh_token, stored) != 0 &&
	    !cfg_save_refresh_token(tokens->refresh_token, tokens->scope)) {
		error->category = STR_CAT_SAVE_RENEWED;
		snprintf(error->detail, sizeof(error->detail), "%s",
		         tr(STR_CHECK_SD_SPACE));
		secure_clear(stored, stored_size);
		secure_clear(tokens, sizeof(*tokens));
		return false;
	}
	if (!tokens->refresh_token[0])
		snprintf(tokens->refresh_token, sizeof(tokens->refresh_token), "%s",
		         stored);
	secure_clear(stored, stored_size);
	return resolve_and_login(tokens, error, session);
}

static void session_worker(void *arg)
{
	(void)arg;
	login.ok = start_session(login.force_pair, &login.error, login.session);
}

/* Cuts the worker's network waits short and joins it: the same pattern as
 * stop_tabs(). DNS is not cut (tls3ds.h), so this may take a moment. */
static void session_cancel(void)
{
	worker_abort(&login.task);
	if (!worker_running(&login.task))
		return;
	tls_set_abort(true);
	worker_join(&login.task);
	tls_set_abort(false);
}

/* --- Reconnecting from the tabs ------------------------------------------ */

/* Where a background start-up puts the session; copied into the tabs'
 * once it is safe, then wiped. */
static spotify_session reconnect_session;

bool reconnect_running(void)
{
	return worker_running(&login.task);
}

void reconnect_start(void)
{
	secure_clear(&login, sizeof(login));
	LightLock_Init(&login.lock);
	login.no_pair = true;
	login.session = &reconnect_session;
	secure_clear(&reconnect_session, sizeof(reconnect_session));
	worker_start(&login.task, session_worker, NULL, SESSION_STACK);
}

/* Once per frame with the tabs. A session that came up waits for the
 * player to be between preparations (its worker reads the session), then
 * replaces the offline one under the session lock. */
reconnect_result reconnect_poll(spotify_session *session)
{
	if (!worker_finished(&login.task))
		return RECONNECT_NONE;
	if (login.ok && player_busy_preparing())
		return RECONNECT_NONE;
	worker_join(&login.task);
	reconnect_result result;
	if (login.ok) {
		LightLock_Lock(&session_lock);
		unsigned epoch = session->epoch + 1;
		*session = reconnect_session;
		session->epoch = epoch;
		session->online = true;
		LightLock_Unlock(&session_lock);
		result = RECONNECT_ONLINE;
	} else {
		result = login_error_allows_offline(login.error.category,
		                                    login.error.transport)
		         ? RECONNECT_OFFLINE : RECONNECT_RESTART;
	}
	secure_clear(&reconnect_session, sizeof(reconnect_session));
	secure_clear(&login, sizeof(login));
	return result;
}

/* Leaving the tabs: a background start-up is cut short and joined. */
void reconnect_stop(void)
{
	if (!worker_running(&login.task))
		return;
	session_cancel();
	secure_clear(&reconnect_session, sizeof(reconnect_session));
	secure_clear(&login, sizeof(login));
}

/* Hands the worker's progress to the login view. Cheap enough for every
 * frame: the view changes nothing when the content is the same. */
static void show_login(void)
{
	if (!login.pairing) {
		view_login_connecting(login.stage, login.paired);
		return;
	}
	pair_view pair;
	pair_snapshot(&pair);
	login_pair_info info = {
		.reason_expired = pair.reason_expired,
		.offline = pair.offline,
		.user_code = pair.user_code,
		.verification_uri = pair.verification_uri,
		.qr_url = pair.qr_url,
	};
	view_login_pairing(&info);
	secure_clear(&pair, sizeof(pair));
}

/* Runs the session start-up in the worker and keeps drawing meanwhile. B
 * cancels a pairing without touching the stored credential; SELECT
 * switches the language. */
login_result run_login(bool force_pair, spotify_session *session,
                              startup_error *error)
{
	secure_clear(&login, sizeof(login));
	LightLock_Init(&login.lock);
	login.force_pair = force_pair;
	login.session = session;
	login.stage = STR_LOGIN_CONNECTING;
	active_view = VIEW_LOGIN;
	show_login();
	frame();

	/* Without a thread, the start-up still works, only without a live
	 * screen: as it always did. */
	if (!worker_start(&login.task, session_worker, NULL, SESSION_STACK))
		worker_run_here(&login.task, session_worker, NULL);

	while (!login.task.done) {
		if (!aptMainLoop()) {
			session_cancel();
			secure_clear(&login, sizeof(login));
			return LOGIN_QUIT;
		}
		hidScanInput();
		show_login();
		login_action action = view_login_update(hidKeysDown());
		if (action == LOGIN_ACTION_LANGUAGE)
			switch_language();
		else if (action == LOGIN_ACTION_CANCEL && login.pairing)
			session_cancel();
		frame();
	}

	__sync_synchronize();
	worker_join(&login.task);
	login_result result = login.ok ? LOGIN_READY : LOGIN_FAILED;
	if (!login.ok)
		*error = login.error;
	secure_clear(&login, sizeof(login));
	return result;
}

/* A credential is saved: the app may start on its downloads. */
bool credential_stored(void)
{
	char stored[512];
	bool ok = cfg_load_refresh_token(stored, sizeof(stored));
	secure_clear(stored, sizeof(stored));
	return ok;
}

/* No Wi-Fi right now, asked of ACU without waiting on anything: a start-up
 * then goes straight to the downloads instead of to its timeouts. */
bool wifi_down(void)
{
	if (R_FAILED(acInit()))
		return false;   /* unknown: try the network as always */
	u32 wifi = 0, status = 0;
	bool wifi_ok = R_SUCCEEDED(ACU_GetWifiStatus(&wifi));
	bool status_ok = R_SUCCEEDED(ACU_GetStatus(&status));
	acExit();
	return login_wifi_down(wifi_ok, wifi, status_ok, status);
}

/* A session for the downloads alone: no host and no token; the username
 * the last session saved, which the downloads index is checked against. */
void offline_session(spotify_session *session)
{
	secure_clear(session, sizeof(*session));
	session->online = false;
	if (!cfg_get("username", session->username, sizeof(session->username)))
		session->username[0] = '\0';
}
