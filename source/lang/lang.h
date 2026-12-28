/* User-facing text in every supported language.
 *
 * The tables live in lang_en.c and lang_es.c, indexed by str_id. Entries that
 * end in _FMT are printf formats: every language must use the same conversion
 * specifiers in the same order (tests/native_logic_test.c checks this).
 * STR_HINT_ entries label one action each in the button bar (docs/STYLES.md
 * 5.6), next to the button's glyph; the limit is the width in pixels.
 * Capitals only start a sentence (STYLES.md 3.3).
 * The tables are UTF-8, accents and all: ui_parse (ui_font.h) draws any
 * character the console's fonts have. No control characters.
 *
 * This module has no 3DS dependencies so the host tests can link it.
 */
#ifndef LANG_H
#define LANG_H

#include <stdbool.h>

typedef enum {
	LANG_EN,
	LANG_ES,
	LANG_COUNT
} lang_id;

typedef enum {
	/* Generic. STR_ERROR is first so a zeroed startup_error reads "Error". */
	STR_ERROR,
	STR_APP_NAME,
	STR_LANG_NAME, /* the language's own name, for the SELECT bubble */
	STR_UNTITLED,
	STR_UNKNOWN_ARTIST,
	STR_NO_VALID_RESPONSE,
	STR_CHECK_SD_SPACE,


	/* Home view. */
	STR_HOME_SEARCH,
	STR_HINT_SEARCH,
	STR_HOME_RECENT,
	STR_HOME_YOUR_PLAYLISTS,
	STR_HOME_SHOW_MORE,
	STR_HOME_EMPTY,
	STR_HOME_FAILED_TITLE,
	STR_HINT_OPEN,
	STR_PLAYLIST_TYPE,
	STR_LIKED_SONGS,
	STR_RESUME_FMT,

	/* Results view. */
	STR_RESULTS_SEARCHING,
	STR_RESULTS_NEW_SEARCH,
	STR_RESULTS_RETRY,
	STR_HINT_PLAY,
	STR_HINT_BACK,
	STR_HINT_CANCEL,
	STR_HINT_RETRY,
	STR_HINT_PAUSE,
	STR_HINT_CHOOSE,
	STR_HINT_PAIR,
	STR_HINT_EXIT,

	/* Detail views (STYLES.md 7.9-7.12). */
	STR_HINT_DETAIL,
	/* Y in a list: the order its queue plays in, as it is now, and the
	 * bubble when it changes. */
	STR_HINT_SHUFFLE_ON,
	STR_HINT_SHUFFLE_OFF,
	/* An artist's biography: open it, close it, scroll it. */
	STR_HINT_BIO,
	STR_HINT_CLOSE,
	STR_HINT_SCROLL,
	/* Over an artist's whole biography, in any language but English:
	 * Spotify serves it in English only (probe_artist step 2). */
	STR_BIO_ENGLISH_ONLY,
	STR_SHUFFLE_ON,
	STR_SHUFFLE_OFF,
	STR_DETAIL_PLAY,
	STR_DETAIL_ARTIST_FMT,
	STR_DETAIL_ALBUM_FMT,
	STR_UNKNOWN_ALBUM,
	STR_DETAIL_LOADING,
	STR_DETAIL_EMPTY,
	STR_DETAIL_FAILED_TITLE,
	/* The detail card on the top screen. Lowercase: they follow a duration
	 * on the same line ("3:42 - track 2 - disc 2"). */
	STR_DETAIL_TRACK_NUMBER_FMT,
	STR_DETAIL_DISC_FMT,
	STR_ALBUM_TYPE_ALBUM,
	STR_ALBUM_TYPE_SINGLE,
	STR_ALBUM_TYPE_COMPILATION,
	STR_ALBUM_TYPE_EP,
	STR_ALBUM_TRACK_ONE,
	STR_ALBUM_TRACKS_FMT,
	STR_ALBUM_TRACKS_CUT_FMT,
	STR_ARTIST_TOP_TRACKS,
	STR_ARTIST_DISCOGRAPHY,
	/* A release's second line: its type and its year. */
	STR_RELEASE_FMT,
	/* The artist's card: monthly listeners, the number already grouped. */
	STR_ARTIST_LISTENERS_FMT,
	STR_ARTIST_LISTENER_ONE,

	/* Settings tab. */
	STR_SETTINGS_RECONNECT,
	STR_SETTINGS_PAIR,
	/* The top screen of Settings: the account, the credits, the licence
	 * (top_about.h). Names stay as they are, outside the tables. */
	STR_ABOUT_USER_FMT,
	STR_ABOUT_PLAN_PREMIUM,
	STR_ABOUT_PLAN_FREE,
	STR_ABOUT_DEVELOPER,
	STR_ABOUT_BASED_ON,
	STR_ABOUT_QR,
	STR_ABOUT_LICENSE,
	STR_ABOUT_DISCLAIMER,

	/* Session start-up. */
	STR_LOGIN_CONNECTING,
	STR_CREDENTIAL_RENEWING,
	STR_AP_SEARCHING,
	STR_AP_AUTHENTICATING,
	STR_LIBRARY_OPENING,
	STR_SERVER_RESOLVING,
	STR_CHECK_NETWORK_FMT,
	STR_ERROR_CODE_FMT,
	STR_NO_AP_RESPONDED,
	STR_INVALID_SERVER_RESPONSE,
	STR_CHECK_WIFI_CONNECTED,
	STR_PS_ENTROPY,

	/* Start-up error categories. */
	STR_CAT_NO_NETWORK,
	STR_CAT_PS_INIT,
	STR_CAT_TLS_INIT,
	STR_CAT_AP_RESOLVE,
	STR_CAT_AP_REJECTED,
	STR_CAT_AP_CONNECT,
	STR_CAT_LOGIN_REFUSED,
	STR_CAT_LOGIN_FAILED,
	STR_CAT_SERVER_RESOLVE,
	STR_CAT_OAUTH_RENEW,
	STR_CAT_SAVE_RENEWED,
	STR_CAT_PAIRING,
	STR_CAT_PAIR_CANCELLED,
	STR_CAT_PAIR_EXPIRED,
	STR_CAT_PAIR_DENIED,
	STR_CAT_PAIR_FAILED,
	STR_CAT_SAVE_CREDENTIALS,

	/* Pairing. */
	STR_PAIR_REQUESTING,
	STR_PAIR_WAITING,
	STR_PAIR_CREDENTIALS_UNCHANGED,
	STR_PAIR_RETRY_NEW_CODE,
	/* The login screens (STYLES.md 7.2, 7.3). */
	STR_LOGIN_STEP_FMT,
	STR_PAIR_HEADING,
	STR_PAIR_HEADING_EXPIRED,
	STR_PAIR_YOUR_CODE,
	STR_PAIR_INSTRUCTIONS,
	STR_PAIR_QR_BODY,
	STR_PAIR_OFFLINE,

	/* Search. */
	STR_SEARCH_HINT,
	STR_SEARCH_CANCELLING,
	STR_SEARCH_FAILED_TITLE,
	STR_SEARCH_HTTP_401,
	STR_SEARCH_HTTP_403,
	STR_SEARCH_HTTP_429,
	STR_SEARCH_CHECK_WIFI,
	STR_ERR_SEARCH_LOAD,
	STR_ERR_SEARCH_THREAD,
	STR_ERR_DETAIL_CONNECT_FMT,
	STR_ERR_DETAIL_THREAD,
	STR_RESULTS_EMPTY,
	STR_RESULTS_IDLE,
	STR_RESULTS_RECENT,
	/* Search results by kind: the D-pad action, and the second line of an
	 * artist, an album or a playlist row. */
	STR_HINT_KIND,
	STR_RESULT_ARTIST,
	STR_RESULT_ALBUM_FMT,
	STR_RESULT_PLAYLIST_FMT,

	/* Playback. */
	STR_PLAYER_ART_LOADING,
	STR_PLAYER_AUDIO_PREPARING,
	STR_PLAYER_AUDIO_KEY,
	STR_PLAYER_DOWNLOAD_CANCELLING,
	STR_PLAYER_FAILED_TITLE,
	STR_PLAYER_INTERRUPTED,
	STR_PLAYER_FINISHED_TITLE,
	STR_PLAYER_IDLE,
	STR_PLAYER_POSITION_FMT,
	STR_HINT_QUEUE,
	STR_HINT_QUEUE_REMOVE,
	STR_QUEUE_OF_FMT,
	STR_QUEUE_ALBUM,
	STR_QUEUE_RADIO,
	STR_QUEUE_BASED_ON_FMT,
	STR_QUEUE_PLAYING_FMT,
	STR_QUEUE_ADDING,
	STR_QUEUE_REMOVE_AGAIN,
	STR_PLAYER_VOLUME,
	/* The bubble after touching the progress bar before the whole track
	 * has downloaded: it cannot move yet. */
	STR_PLAYER_SEEK_WAIT,
	STR_ERR_NO_REFRESH_CREDENTIAL,
	STR_ERR_NO_ACCESS_TOKEN,
	STR_ERR_SAVE_RENEWED_OAUTH,
	STR_ERR_AP_SESSION,
	STR_ERR_NDSP,
	STR_ERR_AUDIO_MEMORY,
	STR_ERR_KEY_REFUSED,
	STR_ERR_KEY_REFUSED_ACCOUNT,
	STR_ERR_DOWNLOAD_THREAD,
	STR_ERR_DECODER_OFFSET,
	STR_ERR_VORBIS_CHANNELS_FMT,
	STR_ERR_VORBIS_OPEN_FMT,
	STR_ERR_DECODER_BLOCK,
	STR_ERR_CHANNELS_CHANGED,
	STR_ERR_DOWNLOAD_FAILED_FMT,
	STR_ERR_NO_VORBIS,
	STR_ERR_VORBIS_TOO_LARGE,
	STR_ERR_NO_AUDIO,
	/* Why a download stopped for good, kept with the track in the
	 * downloads index (in the language of the moment it failed). */
	STR_DL_ERR_UNAVAILABLE,
	STR_DL_ERR_NETWORK,
	STR_DL_ERR_DAMAGED,
	STR_DL_ERR_WRITE,
	STR_DL_ERR_NO_SPACE,
	/* What asking for a download says at once (downloads_add_track). */
	STR_DL_ADDED,
	STR_DL_ALREADY,
	STR_DL_NOT_READY,
	STR_DL_UNREADABLE,
	STR_DL_OTHER_ACCOUNT,
	STR_DL_FULL,
	/* The Playing tab while a downloaded track opens from the card. */
	STR_PLAYER_LOCAL_OPENING,
	/* The download buttons: a track's state, a collection's, and the bar. */
	STR_DL_DOWNLOAD,
	STR_DL_QUEUED,
	STR_DL_PROGRESS_FMT,
	STR_DL_RETRY,
	STR_DL_REMOVE,
	STR_DL_REMOVE_CONFIRM,
	STR_DL_REMOVED,
	STR_DL_ALL_ALBUM,
	STR_DL_ALL_PLAYLIST,
	STR_DL_COLL_WAITING,
	STR_DL_COLL_PROGRESS_FMT,
	STR_DL_DONE,
	/* A downloaded playlist against the service (details_sync). */
	STR_DL_COLL_CHANGED,
	STR_DL_SYNC_FMT,
	STR_DL_SYNC,
	STR_DL_SYNC_CHECKING,
	STR_DL_SYNCED,
	STR_DL_COLL_PREPARING,
	STR_DL_REMOVE_SHORT,
	STR_DL_SYNC_DIFF_FMT,
	STR_DL_SYNCING,
	STR_DL_SYNC_CONFIRM,
	STR_DL_SYNC_PRUNED_FMT,
	STR_DL_REMOVE_FROM,
	STR_HINT_DOWNLOAD,
	/* The downloads category of Settings, and the manager's top screen. */
	STR_SETTINGS_DOWNLOADS,
	/* A switch's value on Settings' top screen. */
	STR_SETTINGS_ON,
	STR_SETTINGS_OFF,
	/* The bubble once syncing the playlists on start synced any. */
	STR_AUTOSYNC_DONE,
	STR_DLV_SECTION_ACTIVE,
	STR_DLV_SECTION_QUEUED_FMT,
	STR_DLV_SECTION_FAILED_FMT,
	STR_DLV_SECTION_DONE_FMT,
	STR_DLV_EMPTY,
	STR_DLV_TRACKS_FMT,
	STR_DLV_CANCEL_CONFIRM,
	STR_DLV_REMOVE_CONFIRM,
	STR_DLV_CANCELLED,
	STR_DLV_PAUSED_NOTICE,
	STR_DLV_RESUMED_NOTICE,
	STR_DLV_SUMMARY_FMT,
	STR_DLV_USED_FMT,
	STR_DLV_FREE_FMT,
	STR_DLV_STATE_RUNNING,
	STR_DLV_STATE_IDLE,
	STR_DLV_STATE_PAUSED,
	STR_DLV_STATE_SD_FULL,
	STR_DLV_STATE_OFFLINE,
	STR_HINT_REMOVE,
	STR_HINT_PAUSE_DOWNLOADS,
	STR_HINT_RESUME_DOWNLOADS,
	/* The Home tab's Downloads and the collections in it. */
	STR_DLH_ALBUM_FMT,
	STR_DLH_PLAYLIST_FMT,
	STR_DLH_ALBUM_PROGRESS_FMT,
	STR_DLH_PLAYLIST_PROGRESS_FMT,
	STR_DLH_SUMMARY_FMT,
	STR_DLH_COLL_SIZE_FMT,
	STR_DLH_EMPTY,
	/* Without a connection: the tabs with the downloads only. */
	STR_OFFLINE_NOTICE,
	STR_OFFLINE_RETRY,
	STR_OFFLINE_STILL,
	/* START once: it takes a second press to leave. */
	STR_EXIT_CONFIRM,
	/* The downloads index could not be written, or was read incomplete. */
	STR_DL_INDEX_NOT_SAVED,
	STR_DL_INDEX_DAMAGED,
	STR_OFFLINE_LOST,
	STR_OFFLINE_CONNECTING,
	STR_ONLINE_AGAIN,
	STR_OFFLINE_SEARCH,
	STR_ERR_OFFLINE_NOT_DOWNLOADED,
	/* Settings' pages (settings_model.h): the categories, the rows, the
	 * options, the button bar, the confirmations and, for the top
	 * screen, what each row does. */
	STR_SETTINGS_CAT_GENERAL,
	STR_SETTINGS_CAT_PLAYBACK,
	STR_SETTINGS_CAT_ACCOUNT,
	STR_SETTINGS_LANGUAGE,
	STR_SETTINGS_SOUND,
	STR_SETTINGS_STEREO,
	STR_SETTINGS_MONO,
	STR_SETTINGS_MANAGER,
	STR_SETTINGS_AUTOSYNC,
	STR_SETTINGS_LYRICS,
	STR_SETTINGS_DESC_LYRICS,
	STR_HINT_LYRICS,
	STR_LYRICS_OFF,
	STR_LYRICS_OFFLINE,
	STR_LYRICS_SEARCHING,
	STR_LYRICS_NONE,
	STR_LYRICS_ERROR,
	STR_SETTINGS_QUEUED_FMT,
	STR_HINT_TURN_ON,
	STR_HINT_TURN_OFF,
	STR_HINT_CHANGE,
	STR_SETTINGS_CONFIRM_RECONNECT,
	STR_SETTINGS_CONFIRM_PAIR,
	STR_SETTINGS_DESC_LANGUAGE,
	STR_SETTINGS_DESC_SOUND,
	STR_SETTINGS_DESC_STEREO,
	STR_SETTINGS_DESC_MONO,
	STR_SETTINGS_DESC_MANAGER,
	STR_SETTINGS_DESC_AUTOSYNC,
	STR_SETTINGS_DESC_RECONNECT,
	STR_SETTINGS_DESC_PAIR,
	/* General: the tab on start, the lid, the recent searches. */
	STR_SETTINGS_START_TAB,
	STR_SETTINGS_TAB_HOME,
	STR_SETTINGS_TAB_SEARCH,
	STR_SETTINGS_TAB_PLAYING,
	STR_SETTINGS_LID,
	STR_SETTINGS_LID_PLAY,
	STR_SETTINGS_LID_SLEEP,
	STR_SETTINGS_CLEAR_SEARCHES,
	STR_SETTINGS_CONFIRM_CLEAR_SEARCHES,
	STR_SETTINGS_SEARCHES_CLEARED,
	STR_SETTINGS_NO_SEARCHES,
	STR_SETTINGS_DESC_START_TAB,
	STR_SETTINGS_DESC_LID,
	STR_SETTINGS_DESC_LID_PLAY,
	STR_SETTINGS_DESC_LID_SLEEP,
	STR_SETTINGS_DESC_CLEAR_SEARCHES,
	/* Playback: the audio's quality and the sleep timer. */
	STR_SETTINGS_STREAM_QUALITY,
	STR_SETTINGS_DOWNLOAD_QUALITY,
	STR_SETTINGS_QUALITY_LOW,
	STR_SETTINGS_QUALITY_NORMAL,
	STR_SETTINGS_QUALITY_HIGH,
	STR_SETTINGS_SLEEP,
	STR_SETTINGS_SLEEP_15,
	STR_SETTINGS_SLEEP_30,
	STR_SETTINGS_SLEEP_60,
	STR_SETTINGS_SLEEP_TRACK,
	STR_SETTINGS_SLEEP_LEFT_FMT,
	STR_SETTINGS_SLEEP_DONE,
	STR_SETTINGS_DESC_STREAM_QUALITY,
	STR_SETTINGS_DESC_DOWNLOAD_QUALITY,
	STR_SETTINGS_DESC_SLEEP,

	/* Under a category's name on Settings' root: what it holds. */
	STR_SETTINGS_SUMMARY_GENERAL,
	STR_SETTINGS_SUMMARY_PLAYBACK,

	/* The status bar (STYLES.md 5.22) and its switch in General. */
	STR_SETTINGS_STATUS_BAR,
	STR_SETTINGS_DESC_STATUS_BAR,
	/* The battery's percentage on the bar: "87 %", "87%". */
	STR_STATUS_BATTERY_FMT,
	/* The sleep timer's minutes left on the bar: "12 min". */
	STR_STATUS_SLEEP_FMT,

	/* Updates (update_logic.h): its page in Settings, the top screen's
	 * card and the bubbles. */
	STR_SETTINGS_CAT_UPDATES,
	STR_SETTINGS_UPDATE_CHECK,
	STR_SETTINGS_UPDATE_NOTES,
	STR_SETTINGS_UPDATE_AUTO,
	STR_SETTINGS_DESC_UPDATE_CHECK,
	STR_SETTINGS_DESC_UPDATE_NOTES,
	STR_SETTINGS_DESC_UPDATE_AUTO,
	STR_UPDATE_IDLE,
	STR_UPDATE_CHECKING,
	STR_UPDATE_CURRENT,
	/* "Version v1.4.0 is available": the tag. */
	STR_UPDATE_AVAILABLE_FMT,
	STR_UPDATE_FAILED,
	STR_UPDATE_LIMITED,
	STR_UPDATE_OFFLINE,
	/* "Installed: v1.3.1". */
	STR_UPDATE_INSTALLED_FMT,
	/* "Installed: v1.3.1 · Latest: v1.4.0". */
	STR_UPDATE_VERSIONS_FMT,
	STR_UPDATE_PUBLISHED_FMT,
	STR_UPDATE_HOW_TO,
	STR_UPDATE_NO_NOTES,
	STR_UPDATE_CHECK_FIRST,
	/* On the tabs, once per start, when a check finds one. */
	STR_UPDATE_BUBBLE,
	/* The category's summary on Settings' root: "v1.3.1, up to date",
	 * "v1.4.0 available". */
	STR_UPDATE_SUMMARY_CURRENT_FMT,
	STR_UPDATE_SUMMARY_AVAILABLE_FMT,

	STR_PLAYER_RESUMING,
	STR_SETTINGS_TAB_LAST,
	STR_COUNT
} str_id;

/* The current language; English until lang_set is called. */
lang_id lang_get(void);
void lang_set(lang_id lang);
/* The language after `lang`, wrapping around: what SELECT switches to. */
lang_id lang_next(lang_id lang);

/* Short codes ("en", "es") for the config file. */
const char *lang_code(lang_id lang);
bool lang_from_code(const char *code, lang_id *out);

/* Text in a given language, falling back to English (then "") when missing. */
const char *lang_text(lang_id lang, str_id id);
/* Text in the current language. */
const char *tr(str_id id);

#endif
