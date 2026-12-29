#include <3ds.h>
#include <malloc.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <3ds/thread.h>

#include "announce.h"
#include "art_cache.h"
#include "artwork.h"
#include "cfg3ds.h"
#include "details.h"
#include "dl_store.h"
#include "downloads.h"
#include "home_feed.h"
#include "icons.h"
#include "http3ds.h"
#include "lang.h"
#include "login_logic.h"
#include "logo.h"
#include "power_logic.h"
#include "queue_feed.h"
#include "queue_logic.h"
#include "search_results.h"
#include "spclient.h"
#include "status_logic.h"
#include "sys3ds.h"
#include "tabbar.h"
#include "thumbs.h"
#include "track.h"
#include "tls3ds.h"
#include "token_logic.h"
#include "top.h"
#include "top_logic.h"
#include "top_update.h"
#include "update3ds.h"
#include "ui.h"
#include "ui_font.h"
#include "view_detail.h"
#include "view_home.h"
#include "view_login.h"
#include "view_player.h"
#include "view_queue.h"
#include "view_results.h"
#include "view_downloads.h"
#include "view_settings.h"
#include "track_list.h"
#include "worker.h"
#include "app.h"
#include "audio.h"
#include "player.h"
#include "queue.h"
#include "search.h"
#include "session.h"
#include "lyrics_feed.h"
#include "top_lyrics.h"

#define SOC_BUFFER 0x100000
#define SEARCH_LIMIT 24
#define SEARCH_QUERY_SIZE 96
/* The image of the detail card on the top screen, apart from cover_art:
 * the player waits for that one before preparing a track, so a detail
 * must never ask it for another image. `detail_art_url` is what it holds,
 * so going back to the same detail costs no download. */
static artwork_state detail_art;
static char detail_art_url[80];
static char detail_art_small[80];
/* The account signed in and its picture, for the Settings top screen
 * (account_start). */
static about_account account;
static artwork_state account_art;
static char account_art_url[80];
/* The last confirmed query, for the home view's repeat button. */
static char home_query[SEARCH_QUERY_SIZE];
screen_view active_view = VIEW_LOGIN;
app_tab active_tab = TAB_HOME;
/* The tabs run with a session that reached Spotify. */
bool net_online = true;
/* Sockets and TLS came up: without them no connection can be tried. */
static bool net_ready = true;
/* Syncing the downloaded playlists on start (Settings, off by default),
 * and whether this run has already swept them all. */
static bool autosync_on;
static bool autosync_done;
/* An applet (the keyboard) drew over both screens. */
static bool screens_lost;

/* Closing the lid over music darkens the screens instead of sleeping. */
static bool ptmu_ready;
static bool lcd_ready;   /* gsp::Lcd can be opened; never kept open */

/* gsp::Lcd is opened only around each call, as ftpd does: a session held
 * for the whole run left the HOME menu hung once the app handed it the
 * console, and the console had to be rebooted. */
static void set_backlights(bool on)
{
	if (R_FAILED(gspLcdInit()))
		return;
	if (on)
		GSPLCD_PowerOnAllBacklights();
	else
		GSPLCD_PowerOffAllBacklights();
	gspLcdExit();
}
static bool screens_dark;
/* Settings: closing the lid over music sleeps like any game instead. */
static bool lid_sleep;
/* Settings: the audio's quality, streamed and downloaded
 * (SETTINGS_QUALITY_*). */
static int stream_quality = SETTINGS_QUALITY_NORMAL;
static int download_quality = SETTINGS_QUALITY_NORMAL;
/* Settings: the tab the app opens on, and whether it has. */
static app_tab start_tab = TAB_HOME;
/* ...or the one it was closed on. */
static bool start_on_last = true;
static bool tabs_started;
/* The tab B on the player goes back to. */
static app_tab player_from = TAB_HOME;
/* NDM drops the Wi-Fi when the lid shuts, sleep or not, unless the app
 * holds the connection in the exclusive infrastructure state. */
static bool ndm_ready;
static bool wifi_held;

static void wifi_hold(bool hold)
{
	if (!ndm_ready || hold == wifi_held)
		return;
	if (hold) {
		if (R_FAILED(NDMU_EnterExclusiveState(
		        NDM_EXCLUSIVE_STATE_INFRASTRUCTURE)))
			return;
		NDMU_LockState();
	} else {
		NDMU_UnlockState();
		NDMU_LeaveExclusiveState();
	}
	wifi_held = hold;
}

static void account_start(const spotify_session *session);
static void account_poll(void);

/* Starts with the language saved in the config, else the console's system
 * language when it is Spanish, else English. */
static void language_init(void)
{
	char code[8];
	lang_id lang;
	if (cfg_get("language", code, sizeof(code)) &&
	    lang_from_code(code, &lang)) {
		lang_set(lang);
		return;
	}
	u8 system = CFG_LANGUAGE_EN;
	if (R_SUCCEEDED(cfguInit())) {
		if (R_FAILED(CFGU_GetSystemLanguage(&system)))
			system = CFG_LANGUAGE_EN;
		cfguExit();
	}
	lang_set(system == CFG_LANGUAGE_ES ? LANG_ES : LANG_EN);
}

/* Stereo or mono, as it was left. */
static void sound_init(void)
{
	char value[8];
	bool mono = cfg_get("sound", value, sizeof(value)) &&
	            strcmp(value, "mono") == 0;
	player_set_mono(mono);
	view_settings_set_value(SETTINGS_ID_SOUND, mono
	                        ? SETTINGS_SOUND_MONO : SETTINGS_SOUND_STEREO);
}

/* What closing the lid does with music on, as it was left: the screens go
 * dark and it plays on unless set to sleep. */
static void lid_init(void)
{
	char value[8];
	lid_sleep = cfg_get("lid", value, sizeof(value)) &&
	            strcmp(value, "sleep") == 0;
	view_settings_set_value(SETTINGS_ID_LID, lid_sleep ? SETTINGS_LID_SLEEP
	                                                   : SETTINGS_LID_PLAY);
}

static void lid_set(int option)
{
	lid_sleep = option == SETTINGS_LID_SLEEP;
	view_settings_set_value(SETTINGS_ID_LID, lid_sleep ? SETTINGS_LID_SLEEP
	                                                   : SETTINGS_LID_PLAY);
	cfg_set_async("lid", lid_sleep ? "sleep" : "play");
}

/* The audio's quality by its option and its name in the config. */
static const char *const quality_names[SETTINGS_QUALITY_COUNT] = {
	[SETTINGS_QUALITY_LOW] = "low",
	[SETTINGS_QUALITY_NORMAL] = "normal",
	[SETTINGS_QUALITY_HIGH] = "high",
};

static int quality_read(const char *key)
{
	char value[16];
	if (cfg_get(key, value, sizeof(value)))
		for (int i = 0; i < SETTINGS_QUALITY_COUNT; i++)
			if (strcmp(value, quality_names[i]) == 0)
				return i;
	return SETTINGS_QUALITY_NORMAL;
}

/* The file to ask for. */
static int quality_format(int option)
{
	if (option == SETTINGS_QUALITY_LOW)
		return SP_FMT_OGG_96;
	if (option == SETTINGS_QUALITY_HIGH)
		return SP_FMT_OGG_320;
	return SP_FMT_OGG_160;
}

int stream_format(void)
{
	return quality_format(stream_quality);
}

static void quality_set(settings_id id, int option, bool save)
{
	if (option < 0 || option >= SETTINGS_QUALITY_COUNT)
		option = SETTINGS_QUALITY_NORMAL;
	if (id == SETTINGS_ID_STREAM_QUALITY)
		stream_quality = option;
	else
		download_quality = option;
	view_settings_set_value(id, option);
	if (save)
		cfg_set_async(id == SETTINGS_ID_STREAM_QUALITY ? "stream_quality"
		                                               : "download_quality",
		              quality_names[option]);
}

static void quality_init(void)
{
	quality_set(SETTINGS_ID_STREAM_QUALITY, quality_read("stream_quality"),
	            false);
	quality_set(SETTINGS_ID_DOWNLOAD_QUALITY,
	            quality_read("download_quality"), false);
}

/* The tab the app opens on, by its option in Settings and its name in the
 * config. "Last used" has no tab of its own (start_on_last). */
static const app_tab start_tabs[SETTINGS_START_COUNT] = {
	[SETTINGS_START_HOME] = TAB_HOME,
	[SETTINGS_START_SEARCH] = TAB_SEARCH,
	[SETTINGS_START_PLAYING] = TAB_PLAYER,
};
static const char *const start_names[SETTINGS_START_COUNT] = {
	[SETTINGS_START_HOME] = "home",
	[SETTINGS_START_SEARCH] = "search",
	[SETTINGS_START_PLAYING] = "playing",
	[SETTINGS_START_LAST] = "last",
};

/* The tab open as the app closed, by its name in the config. */
static const char *const tab_names[] = {
	[TAB_HOME] = "home",
	[TAB_SEARCH] = "search",
	[TAB_PLAYER] = "playing",
	[TAB_SETTINGS] = "settings",
};

static void start_tab_set_option(int option, bool save)
{
	if (option < 0 || option >= SETTINGS_START_COUNT)
		option = SETTINGS_START_LAST;
	start_on_last = option == SETTINGS_START_LAST;
	start_tab = start_tabs[option];
	view_settings_set_value(SETTINGS_ID_START_TAB, option);
	if (save)
		cfg_set_async("start_tab", start_names[option]);
}

static void start_tab_init(void)
{
	char value[16];
	int option = SETTINGS_START_LAST;
	if (cfg_get("start_tab", value, sizeof(value)))
		for (int i = 0; i < SETTINGS_START_COUNT; i++)
			if (strcmp(value, start_names[i]) == 0)
				option = i;
	start_tab_set_option(option, false);
}

/* Where the app was closed, Home when it never was. */
static app_tab last_tab(void)
{
	char value[16];
	if (cfg_get("last_tab", value, sizeof(value)))
		for (int i = 0; i < (int)(sizeof(tab_names) / sizeof(tab_names[0]));
		     i++)
			if (strcmp(value, tab_names[i]) == 0)
				return (app_tab)i;
	return TAB_HOME;
}



/* Syncing the downloaded playlists on start, as it was left: off unless
 * switched on. */
static void autosync_init(void)
{
	char value[4];
	autosync_on = cfg_get("autosync", value, sizeof(value)) &&
	              strcmp(value, "1") == 0;
	view_settings_set_value(SETTINGS_ID_AUTOSYNC, autosync_on);
}

/* Settings: the status bar on the top screen (STYLES.md 5.22), and when
 * the console is read for it next (osGetTime). Hidden, nothing is read. */
static bool status_bar_on = true;
static u64 status_next;
/* The MCU's battery percentage, read every STATUS_PCT_MS (-1 without
 * mcu::HWC: the bar shows the level). */
static bool status_pct_ready;
static int status_pct = -1;
static u64 status_pct_next;


/* Shown unless switched off. */
static void status_bar_init(void)
{
	char value[4];
	status_bar_on = !(cfg_get("statusbar", value, sizeof(value)) &&
	                  strcmp(value, "0") == 0);
	view_settings_set_value(SETTINGS_ID_STATUS_BAR, status_bar_on);
	top_set_status_bar(status_bar_on);
	status_next = status_pct_next = 0;
}

/* The switch in Settings: kept at once, and the top screen moves under the
 * bar or back at the next frame, which also reads the console for it. */
static void status_bar_set(bool on)
{
	status_bar_on = on;
	cfg_set_async("statusbar", on ? "1" : "0");
	view_settings_set_value(SETTINGS_ID_STATUS_BAR, on);
	top_set_status_bar(on);
	status_next = status_pct_next = 0;
}

/* Once per frame with the tabs, the screens lit: while the bar shows,
 * reads the console once a second (STATUS_POLL_MS) for it. top_status.h
 * asks for a frame only when what it draws changes. */
static void status_poll(void)
{
	if (!status_bar_on)
		return;
	u64 now = osGetTime();
	if (now < status_next)
		return;
	status_next = now + STATUS_POLL_MS;
	status_sample s = status_sample_none();
	status_set_clock(&s, sys3ds_clock());
	int level;
	bool adapter;
	if (ptmu_ready && sys3ds_battery(&level, &adapter)) {
		s.battery_level = level;
		s.adapter = adapter;
	}
	if (status_pct_ready && now >= status_pct_next) {
		status_pct_next = now + STATUS_PCT_MS;
		status_pct = sys3ds_battery_pct();
	}
	s.battery_pct = status_pct;
	/* The strength is free; whether there is a connection, AC says at
	 * once. The strength can read 0 with one up (status_wifi_icon). */
	s.wifi_bars = sys3ds_wifi_bars();
	s.wifi_on = !wifi_down();
	s.headset = osIsHeadsetConnected();
	/* The app's own: the same minutes as the sleep timer's row. */
	int sleep = player_sleep_option();
	if (sleep == SETTINGS_SLEEP_TRACK) {
		s.sleep = STATUS_SLEEP_TRACK;
	} else if (sleep != SETTINGS_SLEEP_OFF) {
		int left = status_minutes_left(player_sleep_deadline(), now);
		s.sleep = left > 0 ? left : STATUS_SLEEP_OFF;
	}
	s.downloads = downloads_waiting();
	top_set_status(&s);
}



/* The last searches, newest first, kept in the config (recent_logic.h). */
_Static_assert(SEARCH_QUERY_SIZE == RECENT_QUERY_SIZE,
               "a recent search holds a whole query");
static recent_list recent_searches;

static void recent_init(void)
{
	char value[RECENT_SERIAL_SIZE];
	recent_parse(&recent_searches,
	             cfg_get("searches", value, sizeof(value)) ? value : NULL);
	view_results_set_recent(&recent_searches);
}

/* Settings' "Clear recent searches": the list, the config and the card. */
static void recent_clear(void)
{
	if (recent_searches.count == 0) {
		view_settings_notice(STR_SETTINGS_NO_SEARCHES);
		return;
	}
	recent_parse(&recent_searches, NULL);
	/* An empty value is never written: the key goes instead. */
	cfg_remove_async("searches");
	view_results_set_recent(&recent_searches);
	view_settings_notice(STR_SETTINGS_SEARCHES_CLEARED);
}

/* `query` on top of the recent searches, on the card at once. */
void recent_remember(const char *query)
{
	if (!recent_push(&recent_searches, query))
		return;
	char value[RECENT_SERIAL_SIZE];
	if (recent_serialize(&recent_searches, value, sizeof(value)))
		cfg_set_async("searches", value);
	view_results_set_recent(&recent_searches);
}

/* The language chosen in Settings, at once on every screen, and
 * remembered. */
static void set_language(lang_id lang)
{
	lang_set(lang);
	cfg_set_async("language", lang_code(lang_get()));
}

/* SELECT switches the language from any screen. */
void switch_language(void)
{
	set_language(lang_next(lang_get()));
}

/* Settings' sound output: stereo or mono, at once if the DSP is up (else
 * when the next track starts), and remembered. */
static void set_sound(bool mono)
{
	view_settings_set_value(SETTINGS_ID_SOUND, mono ? SETTINGS_SOUND_MONO
	                                                : SETTINGS_SOUND_STEREO);
	player_set_mono(mono);
	cfg_set_async("sound", mono ? "mono" : "stereo");
}

/* Holding up or down, on the D-pad or the Circle Pad, keeps moving through
 * the lists and between a view's buttons: a first step at once, then one
 * more after NAV_REPEAT_DELAY frames and every NAV_REPEAT_INTERVAL after
 * that (hidKeysDownRepeat). */
#define NAV_REPEAT_DELAY 24
#define NAV_REPEAT_INTERVAL 6
#define NAV_REPEAT_KEYS (KEY_UP | KEY_DOWN)

/* This frame's new presses, with up and down again while held. */
static u32 keys_down(void)
{
	return hidKeysDown() | (hidKeysDownRepeat() & NAV_REPEAT_KEYS);
}


/* --- Screens ------------------------------------------------------------ */

/* Renders a GPU frame only when something changed, else just waits for
 * VBlank: rendering shares the core with the audio thread. While a
 * track plays, the clock changes once a second: the Playing tab's bottom
 * screen and the top screen's "now playing" card on the other tabs show
 * it, so that is one GPU frame per second on any tab (the big cover on the
 * Playing tab has no clock). With nothing playing, the top screen's logo
 * costs no frame at all (STYLES.md 9).
 *
 * Both screens are drawn together. Until the F0 spike confirms on hardware
 * that a target left out of a frame keeps its last image, skipping one is
 * not worth the risk; the top screen costs a few rectangles and quads.
 *
 * With the tabs, top.h draws the top screen (logo, card or big cover, and
 * the search bubble), the active tab's view draws the bottom one and the
 * tab bar goes over it; the artwork's own changes only count while the
 * cover is on screen, and switching tabs always repaints. Before the
 * session, view_login.h draws both screens. */
/* Called every frame: keeps the console awake while music is due, and
 * darkens the screens while the lid is shut over it. */
static void power_poll(void)
{
	if (!ptmu_ready || !lcd_ready)
		return;   /* without both, closing the lid just sleeps as before */
	/* After a finished track the queue goes on with its next one, or with
	 * a radio's next batch once it comes (player_pump). A failed one about
	 * to be left counts the same. */
	bool failing = failure_next() >= 0;
	bool follows = failing ||
	               (!player_sleep_halted() &&
	                (queue_after_end(queue_pos, playback_queue_count,
	                                 repeat_mode, queue_wraps_now()) >= 0 ||
	                 queue_source == QUEUE_RADIO || !queue_feed_idle()));
	/* Asked to sleep with the lid, nothing keeps the console awake. */
	bool awake = !lid_sleep &&
	             power_keep_awake(failing ? PLAYER_PHASE_FINISHED : player_phase_now(),
	                              player_paused_or_held(),
	                              follows, osIsHeadsetConnected());
	u8 shell = 1;
	if (R_FAILED(PTMU_GetShellState(&shell)))
		shell = 1;
	bool lit = power_screens_lit(shell != 0, awake);
	/* Before sleep is allowed again: that sleeps at once if the lid is
	 * shut, and NDM should take the connection back first. */
	wifi_hold(awake);
	if (lit && screens_dark) {
		set_backlights(true);
		screens_dark = false;
		screens_lost = true;
	} else if (!lit && !screens_dark) {
		set_backlights(false);
		screens_dark = true;
	}
	/* Allowing sleep again with the lid shut sleeps at once, which is why
	 * the screens were lit first. */
	if (aptIsSleepAllowed() == awake)
		aptSetSleepAllowed(!awake);
}

/* The queue's page is what the screens show. */
static bool queue_showing(void)
{
	return active_view == VIEW_TABS && active_tab == TAB_PLAYER &&
	       queue_open && !details_active(TAB_PLAYER);
}

/* Lyrics: the setting (on unless turned off), and whether X asked for them
 * on the top screen. */
static bool lyrics_setting;
static bool lyrics_wanted;

static void lyrics_init(void)
{
	char value[4];
	lyrics_setting = !cfg_get("lyrics", value, sizeof(value)) ||
	                 strcmp(value, "0") != 0;
	view_settings_set_value(SETTINGS_ID_LYRICS, lyrics_setting);
}

static void lyrics_set(bool on)
{
	lyrics_setting = on;
	if (!on)
		lyrics_wanted = false;
	cfg_set_async("lyrics", on ? "1" : "0");
	view_settings_set_value(SETTINGS_ID_LYRICS, on);
}

/* Once per frame: the track's lookup, and what the top screen shows. With
 * the setting off nothing is ever sent. */
static void lyrics_sync(void)
{
	const sp_track *track = lyrics_setting && top_music_on(player_phase_now())
	                        ? player_track() : NULL;
	lyrics_feed_tick(track,
	                 lyrics_may_ask(lyrics_setting, net_online,
	                                player_phase_now() == PLAYER_PHASE_PLAYING,
	                                player_preparation_running()));
	/* The document even with them off: they fade out over it. */
	const lyrics_doc *doc = lyrics_setting ? lyrics_feed_doc() : NULL;
	top_lyrics_set(doc, lyrics_feed_serial(),
	               player_phase_now() == PLAYER_PHASE_FINISHED
	               ? UINT32_MAX - 1 : player_position_ms(),
	               status_bar_on,
	               lyrics_shows(lyrics_wanted, lyrics_setting,
	                            lyrics_feed_state()));
	top_set_lyrics(top_lyrics_visible());
}

/* X on the player. */
static void lyrics_press(void)
{
	static const str_id says[] = {
		[LYRICS_SAY_OFF] = STR_LYRICS_OFF,
		[LYRICS_SAY_OFFLINE] = STR_LYRICS_OFFLINE,
		[LYRICS_SAY_SEARCHING] = STR_LYRICS_SEARCHING,
		[LYRICS_SAY_NONE] = STR_LYRICS_NONE,
		[LYRICS_SAY_ERROR] = STR_LYRICS_ERROR,
	};
	lyrics_notice notice = lyrics_toggle(&lyrics_wanted, lyrics_setting,
	                                     net_online, lyrics_feed_state());
	if (notice != LYRICS_SAY_NOTHING)
		view_player_notice(says[notice], notice == LYRICS_SAY_SEARCHING);
}

/* The queue as it is now, to its page. */
static void queue_view_sync(void)
{
	view_queue_set(&(queue_info){
		.tracks = playback_queue,
		.order = playback_order,
		.count = playback_queue_count,
		.current = queue_pos,
		.origin = &queue_from,
		.shuffled = shuffle_on && queue_source != QUEUE_RADIO,
		.repeat = repeat_mode,
		.adding = net_online && queue_source == QUEUE_RADIO &&
		          playback_queue_count < PLAYBACK_QUEUE_MAX &&
		          (!queue_feed_idle() ||
		           queue_wants_more(queue_pos, playback_queue_count)),
	});
}

/* The detail on top of the active tab, if any, for the top screen; its
 * image is asked for when it changes. Opening a detail with no image (an
 * album still loading) drops the last one, so no other detail's picture
 * shows on its card. */
static const detail_doc *top_detail_sync(void)
{
	const detail_doc *doc = NULL;
	if (active_view == VIEW_TABS && details_active(active_tab))
		doc = details_top(active_tab);
	else if (active_view == VIEW_TABS && active_tab == TAB_HOME)
		/* The focused tile's card: a preview of what A opens. */
		doc = view_home_preview();
	else if (queue_showing())
		/* The focused track's card, as in the results. */
		doc = view_queue_preview();
	else if (active_view == VIEW_TABS && active_tab == TAB_SEARCH)
		/* The focused result's card, under the strip of kinds. */
		doc = view_results_preview();
	/* The thumbnail's URL counts too: a card whose cover is not asked for
	 * yet (art empty) would keep showing the last row's. */
	bool cover = doc && strcmp(doc->art, detail_art_url) != 0;
	if (cover || (doc && strcmp(doc->art_small, detail_art_small) != 0)) {
		if (cover) {
			snprintf(detail_art_url, sizeof(detail_art_url), "%s",
			         doc->art);
			artwork_request(&detail_art, detail_art_url);
		}
		snprintf(detail_art_small, sizeof(detail_art_small), "%s",
		         doc->art_small);
		/* The list's thumbnail of it, scaled up, until it comes. */
		artwork_set_preview(&detail_art, detail_art_small);
	}
	return doc;
}

static void update_refresh_settings(void);
static void update_badge(void);

/* What Settings' rows summarise, and which of its actions would stop the
 * music, once per frame: compared, so only a change reaches the screen. */
static void settings_refresh(const player_info *info)
{
	char text[64];
	int waiting = downloads_waiting();
	if (waiting > 0)
		snprintf(text, sizeof(text), tr(STR_SETTINGS_QUEUED_FMT), waiting);
	else
		snprintf(text, sizeof(text), "%s", tr(view_downloads_queue_state()));
	view_settings_set_summary(SETTINGS_ID_MANAGER, text);
	/* The account's name is personal, but Settings is where it shows. */
	view_settings_set_summary(SETTINGS_ID_CAT_ACCOUNT,
	                          !net_online ? tr(STR_DLV_STATE_OFFLINE)
	                          : account.display_name[0] ? account.display_name
	                          : account.username);
	bool music = top_music_on(info->phase);
	/* Offline, reconnecting stays in the tabs and the music plays on. */
	view_settings_set_value(SETTINGS_ID_RECONNECT, music && net_online);
	view_settings_set_value(SETTINGS_ID_PAIR, music);
	/* New downloads take the chosen quality. */
	downloads_set_format(quality_format(download_quality));
	/* Deleting the searches asks twice, when there are any. */
	view_settings_set_value(SETTINGS_ID_CLEAR_SEARCHES,
	                        recent_searches.count > 0);
	update_refresh_settings();
}

void frame(void)
{
	/* 0: the login view; 1 + tab: that tab. */
	static int drawn_screen = -1;
	artwork_poll(&cover_art);
	artwork_poll(&detail_art);
	artwork_poll(&account_art);
	power_poll();
	if (screens_dark) {
		/* Nobody can see them: drawing would only cost battery. The
		 * repaint comes when the lid opens. */
		gspWaitForVBlank();
		return;
	}
	bool restored = ui_take_restored() || screens_lost;
	screens_lost = false;
	bool tabs = active_view == VIEW_TABS;
	int screen = tabs ? 1 + (int)active_tab : 0;
	bool changed;
	if (!tabs) {
		changed = view_login_dirty();
	} else {
		player_info info = player_snapshot();
		view_player_set(&info);
		if (queue_showing())
			queue_view_sync();
		top_set(&info);
		top_set_detail(top_detail_sync(), &detail_art);
		top_set_queue(queue_showing());
		lyrics_sync();
		results_strip strip;
		bool listed = view_results_strip(&strip);
		top_set_results(top_shows_strip(active_tab,
		                                details_active(active_tab), listed)
		                ? &strip : NULL);
		top_set_settings(view_settings_in_manager() ? TOP_SETTINGS_MANAGER
		                 : view_settings_at_root() ? TOP_SETTINGS_ROOT
		                 : view_settings_in_updates() ? TOP_SETTINGS_UPDATES
		                 : TOP_SETTINGS_PAGE);
		settings_refresh(&info);
		status_poll();
		update_badge();
		announce_tick();
		changed = tabbar_dirty() || top_dirty(active_tab, &cover_art) ||
		          announce_dirty();
		if (details_active(active_tab))
			changed |= view_detail_dirty(details_top(active_tab));
		else switch (active_tab) {
		case TAB_HOME:
			changed |= view_home_dirty();
			break;
		case TAB_SEARCH:
			changed |= view_results_dirty();
			break;
		case TAB_PLAYER:
			if (queue_open)
				changed |= view_queue_dirty();
			else
				changed |= view_player_dirty();
			break;
		default:
			changed |= view_settings_in_manager() ? view_downloads_dirty()
			                                      : view_settings_dirty();
			break;
		}
	}
	if (!restored && screen == drawn_screen && !changed) {
		gspWaitForVBlank();
		return;
	}
	ui_begin();
	ui_scene(GFX_TOP);
	if (!tabs)
		view_login_draw_top();
	else
		top_draw(active_tab, &cover_art);
	ui_scene(GFX_BOTTOM);
	if (!tabs) {
		view_login_draw_bottom();
	} else if (details_active(active_tab)) {
		view_detail_draw_bottom(details_top(active_tab));
		announce_draw();
		tabbar_draw();
	} else {
		switch (active_tab) {
		case TAB_HOME:
			view_home_draw_bottom();
			break;
		case TAB_SEARCH:
			view_results_draw_bottom();
			break;
		case TAB_PLAYER:
			if (queue_open)
				view_queue_draw_bottom();
			else
				view_player_draw_bottom();
			break;
		default:
			if (view_settings_in_manager())
				view_downloads_draw_bottom();
			else
				view_settings_draw_bottom();
			break;
		}
		announce_draw();
		tabbar_draw();
	}
	ui_end();
	drawn_screen = screen;
}

/* Only a confirmed query replaces `query`: cancelling the keyboard keeps the
 * last search for the home view's repeat chip. */
static bool ask_search_query(char query[SEARCH_QUERY_SIZE])
{
	char typed[SEARCH_QUERY_SIZE] = {0};
	SwkbdState keyboard;
	swkbdInit(&keyboard, SWKBD_TYPE_NORMAL, 1, SEARCH_QUERY_SIZE - 1);
	swkbdSetValidation(&keyboard, SWKBD_NOTEMPTY_NOTBLANK, 0, -1);
	swkbdSetHintText(&keyboard, tr(STR_SEARCH_HINT));
	/* No sound comes out while the applet is open: the track waits. */
	player_hold(true);
	bool confirmed = swkbdInputText(&keyboard, typed, sizeof(typed)) ==
	                 SWKBD_BUTTON_CONFIRM;
	player_hold(false);
	if (confirmed)
		memcpy(query, typed, sizeof(typed));
	/* The keyboard applet takes over both screens. */
	artwork_invalidate(&cover_art);
	artwork_invalidate(&detail_art);
	screens_lost = true;
	return confirmed;
}

/* The keyboard, then the search on its tab. */
static void keyboard_search(const spotify_session *session,
                            char query[SEARCH_QUERY_SIZE])
{
	if (!ask_search_query(query) || !query[0])
		return;
	search_start(session, query);
	switch_tab(TAB_SEARCH);
}

/* Plays result `index`, straight from the list: there is no selection
 * screen in between. A result stands alone, so a radio from it follows;
 * the other results are only what else the search found. */
static void play_from_results(spotify_session *session, int index)
{
	if (index < 0 || index >= search_found()->count)
		return;
	/* The thumbnails must not compete with the track's preparation
	 * (STYLES.md 9); they resume, kept, once its download starts. */
	view_results_allow_thumbs(false);
	queue_play_radio(session, &search_found()->tracks[index]);
	switch_tab(TAB_PLAYER);
}

/* --- Details ----------------------------------------------------------- */

/* Plays the detail on top of `tab` from its focused track: with the whole
 * list it holds as the queue (an album, an artist, a playlist, or the list
 * a track's detail was opened from), or, for a track that stands alone, a
 * radio from it. The queue is a copy, whatever the document does
 * afterwards. */
static void play_from_detail(spotify_session *session, app_tab tab)
{
	const detail_doc *doc = details_top(tab);
	if (!doc || doc->count <= 0)
		return;
	const sp_track *pick = &doc->tracks[doc->selected];
	/* The track already playing: show it rather than start it again. */
	const sp_track *now = player_track();
	bool same = now && strcmp(now->uri, pick->uri) == 0 &&
	            (player_phase_now() == PLAYER_PHASE_LOADING ||
	             player_phase_now() == PLAYER_PHASE_PLAYING);
	if (!same) {
		/* As from the results: the thumbnails wait for the preparation
		 * (STYLES.md 9). */
		view_results_allow_thumbs(false);
		if (doc->kind == DETAIL_TRACK && doc->single)
			queue_play_radio(session, pick);
		else if (doc->rows)
			queue_play_rows(session, doc);
		else
			queue_play_list(session, doc);
	}
	/* The Playing tab shows the player, not a detail or the queue left
	 * open there; the queue is copied, so this may be the document just
	 * played. */
	queue_open = false;
	details_clear(TAB_PLAYER);
	switch_tab(TAB_PLAYER);
}

/* A playlist's random button: shuffle goes on and one of the songs listed
 * plays, not the one already playing while there is another. */
static void play_random(spotify_session *session, app_tab tab)
{
	detail_doc *doc = details_top(tab);
	if (!doc || doc->count <= 0)
		return;
	const sp_track *now = player_track();
	int pick = -1, seen = 0;
	for (int i = 0; i < doc->count; i++) {
		if (doc->rows &&
		    (doc->rows[i].kind != TRACK_ROW_TRACK || doc->rows[i].off))
			continue;
		if (now && strcmp(now->uri, doc->tracks[i].uri) == 0) {
			if (pick < 0)
				pick = i;
			continue;
		}
		if (queue_random((uint32_t)++seen) == 0)
			pick = i;
	}
	if (pick < 0)
		return;
	if (!shuffle_on)
		toggle_shuffle();
	doc->selected = pick;
	play_from_detail(session, tab);
}

/* The detail of the focused result, on the Search tab's stack: tracks
 * only, the view offers X nowhere else. */
static void open_result_detail(void)
{
	if (view_results_kind() != RESULT_TRACKS)
		return;
	details_open_track(TAB_SEARCH, search_found()->tracks,
	                   search_found()->count,
	                   view_results_selected(), true);
	switch_tab(TAB_SEARCH);
}

/* A on a result: a track plays; an artist, an album or a playlist opens
 * its detail on the Search tab's stack, B coming back to the list as it
 * was. */
static void open_result(spotify_session *session)
{
	int i = view_results_selected();
	result_kind kind = view_results_kind();
	if (kind == RESULT_TRACKS) {
		play_from_results(session, i);
		return;
	}
	const search_job *found = search_found();
	if (i < 0 || i >= found->kind_count[kind])
		return;
	switch (kind) {
	case RESULT_ARTISTS:
		details_open_artist(TAB_SEARCH, found->artists[i].uri);
		break;
	case RESULT_ALBUMS:
		details_open_album(TAB_SEARCH, found->albums[i].uri);
		break;
	case RESULT_PLAYLISTS:
		details_open_playlist(TAB_SEARCH, found->playlists[i].uri);
		break;
	default:
		return;
	}
	switch_tab(TAB_SEARCH);
}

/* A link of the Playing tab: the detail of the track playing, of its
 * artist or of its album, on that tab's stack. The track detail gets a
 * copy of the queue, which may change afterwards, so "Play" there plays
 * this queue again from this track; from a radio, a new radio from it. */
static void open_playing_detail(detail_kind kind)
{
	const sp_track *track = player_track();
	if (!track)
		return;
	switch (kind) {
	case DETAIL_ARTIST:
		details_open_artist(TAB_PLAYER, track->artist_uri);
		break;
	case DETAIL_ALBUM:
		details_open_album(TAB_PLAYER, track->album_uri);
		break;
	default:
		details_open_track(TAB_PLAYER, playback_queue, playback_queue_count,
		                   player_index(), queue_source == QUEUE_RADIO);
		if (details_top(TAB_PLAYER))
			details_top(TAB_PLAYER)->origin = queue_from;
		break;
	}
	switch_tab(TAB_PLAYER);
}

/* `t` kept on the SD card (or a failed download of it tried again). When
 * it is the track that plays, the player holds its key and its file: they
 * go with it, so the download asks the access point for nothing. Returns
 * what to tell the user. */
static str_id download_track(const sp_track *t)
{
	if (!t)
		return STR_DL_NOT_READY;
	const track_stream *ts = player_keyed_stream(t->uri);
	return ts ? downloads_add_track_keyed(t, ts->key, ts->file_id,
	                                         ts->format)
	             : downloads_add_track(t);
}

static bool good_news(str_id said)
{
	return said == STR_DL_ADDED || said == STR_DL_ALREADY ||
	       said == STR_DL_REMOVED || said == STR_DL_SYNCING;
}

/* X on the Playing tab: the track that plays, kept on the SD card. */
static void download_playing(void)
{
	const sp_track *t = player_track();
	if (!t)
		return;
	str_id said = download_track(t);
	view_player_notice(said, good_news(said));
}

/* The track detail's download button, as it is now: download (or retry),
 * remove, or take it out of the download it was opened from. Queued and
 * downloading tracks have it disabled. */
static void download_from_detail(const detail_doc *doc, const sp_track *t)
{
	if (!t)
		return;
	dl_state state = DL_QUEUED;
	bool alone = false;
	bool known = downloads_track_state(t->uri, &state, NULL, &alone);
	bool in_coll = downloads_track_in_collection(doc->from_coll, t->uri);
	const sp_track *playing = player_track();
	str_id said;
	switch (dl_track_button(known, state, alone, in_coll)) {
	case DL_BUTTON_DOWNLOAD:
	case DL_BUTTON_RETRY:
		said = download_track(t);
		break;
	case DL_BUTTON_REMOVE:
		downloads_remove(t->uri);
		said = STR_DL_REMOVED;
		break;
	case DL_BUTTON_REMOVE_FROM:
		downloads_remove_from_collection(doc->from_coll, t->uri,
		                                 playing ? playing->uri : NULL);
		said = STR_DL_REMOVED;
		/* The copy on the card it came from no longer lists it: back to
		 * it. Online the detail stays, its button saying "Download". */
		if (doc->from_card) {
			details_back(active_tab);
			switch_tab(active_tab);
		}
		break;
	default:
		return;
	}
	view_detail_notice(said, good_news(said));
}

/* An album's or playlist's kind, as the downloads take it. */
static dl_coll_kind collection_kind(const detail_doc *doc)
{
	bool album = doc->kind == DETAIL_ALBUM ||
	             (doc->kind == DETAIL_OFFLINE_COLLECTION && doc->offline_album);
	return album ? DL_COLL_ALBUM : DL_COLL_PLAYLIST;
}

/* An album's or playlist's button over its list. */
static void download_collection(const detail_doc *doc)
{
	str_id said = downloads_add_collection(collection_kind(doc), doc->uri,
	                                       doc->title, doc->art);
	view_detail_notice(said, good_news(said));
}

/* A downloaded album or playlist left as the list `keep` (`n` gids, may be
 * NULL) its check read: what is gone deleted, what it lacks downloaded,
 * in its place. The track that plays keeps its file until the next start.
 * What downloads_sync_collection says. */
static str_id apply_sync(dl_coll_kind kind, const char *uri,
                         const char *name, const char *art,
                         const uint8_t (*keep)[16], int n, int *pruned)
{
	const sp_track *playing = player_track();
	return downloads_sync_collection(kind, uri, name, art, keep, n,
	                                 playing ? playing->uri : NULL, pruned);
}

/* "Sync" over a downloaded playlist: after a failed check, the check
 * again; else the copy on the card left as the list its check read. */
static void sync_collection(const detail_doc *doc)
{
	sync_state checked = details_sync(doc->uri, NULL, NULL);
	if (checked == SYNC_FAILED) {
		details_sync_retry(doc->uri);
		return;
	}
	const uint8_t (*keep)[16] = NULL;
	int n = checked == SYNC_DONE ? details_sync_gids(doc->uri, &keep) : 0;
	int pruned = 0;
	str_id said = apply_sync(collection_kind(doc), doc->uri, doc->title,
	                         doc->art, keep, n, &pruned);
	if (said == STR_DL_SYNC_PRUNED_FMT)
		view_detail_notice_count(said, pruned, true);
	else
		view_detail_notice(said, good_news(said));
}

/* A detail is on top of the active tab: its view has the input. */
static void detail_input(spotify_session *session, u32 down)
{
	detail_doc *doc = details_top(active_tab);
	detail_action action = view_detail_update(doc, down);
	/* A playlist near the end of what is loaded asks for its next page. */
	details_follow(active_tab);
	/* The track the action is about: the one shown, or the focused row,
	 * as the view has just written it back. Opening a level copies what
	 * it needs from this one, which stays on the stack under it. */
	const sp_track *track = doc->count > 0 ? &doc->tracks[doc->selected]
	                                       : NULL;
	switch (action) {
	case DETAIL_ACTION_PLAY:
		play_from_detail(session, active_tab);
		break;
	case DETAIL_ACTION_RANDOM:
		play_random(session, active_tab);
		break;
	case DETAIL_ACTION_ARTIST:
		if (track)
			details_open_artist(active_tab, track->artist_uri);
		switch_tab(active_tab);
		break;
	case DETAIL_ACTION_ALBUM:
		if (track)
			details_open_album(active_tab, track->album_uri);
		switch_tab(active_tab);
		break;
	case DETAIL_ACTION_OPEN_TRACK: {
		/* The list comes along, as from the results: "Play" there queues
		 * this album or artist. Only its tracks: the Downloads'
		 * collections and an artist's headers and releases are no tracks
		 * to play. */
		int from, n;
		if (details_track_span(doc, &from, &n) && doc->selected >= from &&
		    doc->selected < from + n) {
			/* From a downloaded album or playlist: the track's download
			 * button can take it out of that one. */
			bool held = doc->kind == DETAIL_OFFLINE_COLLECTION ||
			            ((doc->kind == DETAIL_ALBUM ||
			              doc->kind == DETAIL_PLAYLIST) &&
			             downloads_track_in_collection(
			                 doc->uri, doc->tracks[doc->selected].uri));
			char coll[SP_URI_MAX];
			snprintf(coll, sizeof(coll), "%s", held ? doc->uri : "");
			bool card = doc->kind == DETAIL_OFFLINE_COLLECTION;
			details_open_track(active_tab, doc->tracks + from, n,
			                   doc->selected - from, false);
			detail_doc *opened = details_top(active_tab);
			if (opened && opened != doc && opened->kind == DETAIL_TRACK) {
				snprintf(opened->from_coll, sizeof(opened->from_coll), "%s",
				         coll);
				opened->from_card = card && held;
				opened->origin = origin_of(doc);
			}
		}
		switch_tab(active_tab);
		break;
	}
	case DETAIL_ACTION_OPEN_ALBUM:
		/* A release of the artist's discography: its row's URI is the
		 * album's. */
		if (track)
			details_open_album(active_tab, track->uri);
		switch_tab(active_tab);
		break;
	case DETAIL_ACTION_OPEN_COLLECTION:
		if (track)
			details_open_offline_collection(active_tab, track->uri);
		switch_tab(active_tab);
		break;
	case DETAIL_ACTION_REMOVE_ALL: {
		char uri[SP_URI_MAX];
		snprintf(uri, sizeof(uri), "%s", doc->uri);
		if (doc->kind != DETAIL_OFFLINE_COLLECTION) {
			/* The playlist or album stays on screen: its button says
			 * "Download" again. */
			downloads_remove(uri);
			view_detail_notice(STR_DL_REMOVED, true);
			break;
		}
		/* The copy on the card shows nothing any more: back to where it
		 * came from. */
		details_back(active_tab);
		downloads_remove(uri);
		switch_tab(active_tab);
		if (details_active(active_tab))
			view_detail_notice(STR_DL_REMOVED, true);
		break;
	}
	case DETAIL_ACTION_SYNC:
		sync_collection(doc);
		break;
	case DETAIL_ACTION_RETRY:
		details_retry(active_tab);
		break;
	case DETAIL_ACTION_BACK:
		details_back(active_tab);
		/* The level below, or the tab's own view, starts afresh. */
		switch_tab(active_tab);
		break;
	case DETAIL_ACTION_LANGUAGE:
		switch_language();
		break;
	case DETAIL_ACTION_SHUFFLE:
		toggle_shuffle();
		break;
	case DETAIL_ACTION_DOWNLOAD:
		download_from_detail(doc, track);
		break;
	case DETAIL_ACTION_DOWNLOAD_ALL:
		download_collection(doc);
		break;
	default:
		break;
	}
}

/* --- Tabs -------------------------------------------------------------- */

static void update_close_notes(void);

/* Shows `tab`: its view starts with no press in progress. */
void switch_tab(app_tab tab)
{
	/* A picker left open in Settings closes, and so do the notes. */
	if (active_tab == TAB_SETTINGS && tab != TAB_SETTINGS) {
		view_settings_leave();
		update_close_notes();
	}
	if (tab == TAB_PLAYER && active_tab != TAB_PLAYER)
		player_from = active_tab;
	active_tab = tab;
	tabbar_set_active(tab);
	/* A detail left open on the tab is still there (STYLES.md 7.9). */
	if (details_active(tab)) {
		view_detail_enter();
		return;
	}
	switch (tab) {
	case TAB_HOME:
		view_home_enter();
		break;
	case TAB_SEARCH:
		view_results_enter();
		break;
	case TAB_PLAYER:
		if (queue_open)
			view_queue_enter();
		else
			view_player_enter();
		break;
	default:
		if (view_settings_in_manager())
			view_downloads_enter();
		else
			view_settings_enter();
		break;
	}
}

/* A row of the downloads manager opened in the Home tab: a downloaded
 * track's detail, or its album's or playlist's. */
static void open_from_manager(dlv_action action)
{
	if (action == DLV_ACTION_OPEN_TRACK) {
		static sp_track track;
		if (view_downloads_target_track(&track))
			details_open_track(TAB_HOME, &track, 1, 0, true);
	} else {
		char uri[SP_URI_MAX];
		dl_coll_kind kind;
		if (!view_downloads_target_collection(uri, sizeof(uri), &kind))
			return;
		/* The copy on the card: no network needed. */
		details_open_offline_collection(TAB_HOME, uri);
	}
	switch_tab(TAB_HOME);
}

/* Where the tabs go when they end. */
typedef enum {
	TABS_EXIT,       /* close the app */
	TABS_RECONNECT,  /* start the session again */
	TABS_PAIR        /* pair another account */
} tabs_exit;

/* A bubble on whichever view shows: what a reconnection came to. */
void tabs_notice(str_id text, bool ok)
{
	if (details_active(active_tab)) {
		view_detail_notice(text, ok);
		return;
	}
	switch (active_tab) {
	case TAB_HOME:
		view_home_notice(text, ok);
		break;
	case TAB_SEARCH:
		view_results_notice(text, ok);
		break;
	case TAB_PLAYER:
		if (queue_open)
			view_queue_notice(text, ok);
		else
			view_player_notice(text, ok);
		break;
	default:
		if (view_settings_in_manager())
			view_downloads_notice(text, ok);
		else
			view_settings_notice(text);
		break;
	}
}

/* "Retry connection" offline: with no Wi-Fi it says so at once; with Wi-Fi
 * the start-up runs in the background while the downloads go on playing. */
static void try_reconnect(void)
{
	if (reconnect_running())
		return;
	if (!net_ready || wifi_down()) {
		tabs_notice(STR_OFFLINE_STILL, false);
		return;
	}
	reconnect_start();
	tabs_notice(STR_OFFLINE_CONNECTING, true);
}

/* With the setting on, the first time this run has a connection: every
 * downloaded playlist checked and synced in the background (details.h). */
static void autosync_start(void)
{
	if (!autosync_on || autosync_done || !net_online)
		return;
	details_autosync_start();
	downloads_log("sweep: started");
}

/* A sync the engine could not take yet (STR_DL_FULL: as many collections
 * wait to be resolved as it holds) is tried again this often, not every
 * frame. */
#define AUTOSYNC_RETRY_MS 3000

/* Once per frame, after details_poll: the playlist the sweep found
 * changed is synced as its Sync button would, deletions included, with no
 * confirmation; at the end, a bubble if any was. */
static void autosync_poll(void)
{
	static u64 retry_at;
	const char *uri;
	const uint8_t (*keep)[16];
	int n;
	if (details_autosync_peek(&uri, &keep, &n)) {
		if (osGetTime() < retry_at)
			return;
		const dl_index *idx = downloads_index();
		int c = idx ? dl_find_collection(idx, uri) : -1;
		if (c < 0) {
			details_autosync_taken();   /* deleted meanwhile */
			return;
		}
		const dl_collection *coll = &idx->colls[c];
		int pruned = 0;
		str_id said = apply_sync(coll->kind, uri, coll->name, coll->art, keep,
		                         n, &pruned);
		if (said == STR_DL_FULL || said == STR_DL_NOT_READY) {
			retry_at = osGetTime() + AUTOSYNC_RETRY_MS;
			return;
		}
		retry_at = 0;
		details_autosync_taken();
		return;
	}
	int synced = 0;
	if (details_autosync_finished(&synced)) {
		autosync_done = true;
		if (synced > 0)
			tabs_notice(STR_AUTOSYNC_DONE, true);
	}
}

/* The switch in Settings: kept at once; switched on with a connection, the
 * sweep starts if this run has not had it, and off, it stops. */
static void autosync_set(bool on)
{
	autosync_on = on;
	cfg_set_async("autosync", autosync_on ? "1" : "0");
	view_settings_set_value(SETTINGS_ID_AUTOSYNC, autosync_on);
	if (autosync_on)
		autosync_start();
	else
		details_autosync_cancel();
}



/* --- Updates ------------------------------------------------------------ */

/* Whether a newer release is out (update3ds.h, STYLES.md 7.8). With the
 * setting on (the default), asked once per run, UPDATE_DELAY_MS after the
 * tabs first have a connection, so the home feed goes first; and again
 * whenever Settings asks. A newer one found on its own says so once, in
 * an announcement over whatever shows (announce.h). Nothing is kept:
 * every run asks afresh. */
#define UPDATE_DELAY_MS 5000

typedef struct {
	update_status result;   /* tag, date and notes */
	update_fetch_result rc;
} update_job;

static update_job update_work;
static worker update_task;
/* What the top screen and Settings show (top_update.h). */
static update_status update_info;
static bool update_auto = true;
/* This run's automatic check: when it is due (0: not yet scheduled), and
 * whether it ran. */
static u64 update_due;
static bool update_auto_done;
/* The check in flight was asked for in Settings: its outcome, a bubble
 * there. */
static bool update_manual;

static void update_changed(void)
{
	update_info.serial++;
}

static void update_worker_entry(void *arg)
{
	update_job *job = arg;
	char error[160];
	job->rc = update_fetch_latest(&job->result, error, sizeof(error));
}

/* Asks now: in Settings (`manual`) or when the automatic check is due. A
 * check already in flight is not asked twice. */
static void update_start(bool manual)
{
	if (worker_running(&update_task)) {
		update_manual |= manual;
		return;
	}
	if (!net_online) {
		update_info.state = UPDATE_OFFLINE;
		update_changed();
		if (manual)
			view_settings_notice(STR_UPDATE_OFFLINE);
		return;
	}
	memset(&update_work, 0, sizeof(update_work));
	update_manual = manual;
	bool started = worker_start(&update_task, update_worker_entry,
	                            &update_work, 16 * 1024);
	/* What an earlier answer said still shows while it asks again. */
	update_info.state = started ? UPDATE_CHECKING : UPDATE_FAILED;
	update_changed();
	if (!started && manual)
		view_settings_notice(STR_UPDATE_FAILED);
}

/* Once per frame with the tabs: the automatic check when it is due, an
 * answer taken in, and the news announced. */
static void update_poll(void)
{
	if (update_auto && !update_auto_done && update_due &&
	    osGetTime() >= update_due && net_online) {
		update_auto_done = true;
		update_start(false);
	}
	if (worker_poll(&update_task)) {
		const update_status *r = &update_work.result;
		str_id said = STR_COUNT;
		switch (update_work.rc) {
		case UPDATE_FETCH_OK:
			memcpy(update_info.tag, r->tag, sizeof(update_info.tag));
			memcpy(update_info.date, r->date, sizeof(update_info.date));
			memcpy(update_info.notes, r->notes, sizeof(update_info.notes));
			update_info.state = update_is_newer(r->tag, update_installed())
			                    ? UPDATE_AVAILABLE : UPDATE_CURRENT;
			/* A newer one shows itself on the top screen. */
			if (update_info.state == UPDATE_CURRENT)
				said = STR_UPDATE_CURRENT;
			break;
		case UPDATE_FETCH_NONE:
			/* No release at all: nothing newer than this. */
			update_info.state = UPDATE_CURRENT;
			said = STR_UPDATE_CURRENT;
			break;
		case UPDATE_FETCH_LIMITED:
			update_info.state = UPDATE_FAILED;
			said = STR_UPDATE_LIMITED;
			break;
		default:
			update_info.state = UPDATE_FAILED;
			said = STR_UPDATE_FAILED;
			break;
		}
		update_changed();
		if (update_manual && said != STR_COUNT)
			view_settings_notice(said);
		else if (!update_manual && update_info.state == UPDATE_AVAILABLE)
			/* Over whatever shows, tab or detail (announce.h). */
			announce_show(STR_UPDATE_BUBBLE);
		update_manual = false;
	}
}

/* The Settings tab's mark: up while a newer version is known whose page
 * has not been on screen. Seen for this run, as the check itself is. */
static void update_badge(void)
{
	static char seen[UPDATE_TAG_MAX];
	if (active_tab == TAB_SETTINGS && view_settings_in_updates())
		memcpy(seen, update_info.tag, sizeof(seen));
	tabbar_set_update(update_unseen(update_info.tag, update_installed(),
	                                seen));
}

/* With the tabs, online: the automatic check, once per run. */
static void update_schedule(void)
{
	if (update_auto && !update_auto_done && !update_due && net_online)
		update_due = osGetTime() + UPDATE_DELAY_MS;
}

/* Leaving the tabs: a check in flight is cut short (its network waits
 * fail within TLS_ABORT_SLICE_MS) and asked again by the next tabs. */
static void update_stop(void)
{
	if (!worker_running(&update_task))
		return;
	worker_join(&update_task);
	if (!update_manual)
		update_auto_done = false;
	update_due = 0;
	update_manual = false;
	update_info.state = update_info.tag[0]
	                    ? (update_is_newer(update_info.tag, update_installed())
	                       ? UPDATE_AVAILABLE : UPDATE_CURRENT)
	                    : UPDATE_IDLE;
	update_changed();
}

/* "What's new": the notes on the top screen, scrolled by the D-pad until
 * A or B (STYLES.md 7.8); before any answer, a bubble says to ask. */
static void update_open_notes(void)
{
	if (!update_info.tag[0]) {
		view_settings_notice(STR_UPDATE_CHECK_FIRST);
		return;
	}
	top_update_set_reading(true);
	view_settings_set_reading(true);
}

static void update_close_notes(void)
{
	if (!top_update_reading())
		return;
	top_update_set_reading(false);
	view_settings_set_reading(false);
}

/* While the notes are open: the D-pad scrolls them, a line up or down, a
 * page left or right; A or B closes them, and so does a touch, which the
 * page then takes as usual. What they use is taken out of `*down`. */
static void update_notes_input(u32 *down)
{
	if (!top_update_reading())
		return;
	if (!view_settings_in_updates()) {
		update_close_notes();
		return;
	}
	u32 keys = *down;
	int page = top_update_page_lines();
	int step = (keys & KEY_UP) ? -1 : (keys & KEY_DOWN) ? 1
	         : (keys & KEY_LEFT) ? -page : (keys & KEY_RIGHT) ? page : 0;
	if (step)
		top_update_scroll(step);
	if (keys & (KEY_A | KEY_B | KEY_TOUCH))
		update_close_notes();
	*down &= ~(u32)(KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT | KEY_A |
	                KEY_B);
}

/* Settings' summary of the category: the version, and what the check
 * found. */
static void update_refresh_settings(void)
{
	char text[64];
	switch (update_info.state) {
	case UPDATE_AVAILABLE:
		snprintf(text, sizeof(text), tr(STR_UPDATE_SUMMARY_AVAILABLE_FMT),
		         update_info.tag);
		break;
	case UPDATE_CURRENT:
		snprintf(text, sizeof(text), tr(STR_UPDATE_SUMMARY_CURRENT_FMT),
		         update_installed());
		break;
	case UPDATE_CHECKING:
		snprintf(text, sizeof(text), "%s", tr(STR_UPDATE_CHECKING));
		break;
	default:
		snprintf(text, sizeof(text), "%s", update_installed());
		break;
	}
	view_settings_set_summary(SETTINGS_ID_CAT_UPDATES, text);
}

/* Checking on start, as it was left: on unless switched off. */
static void update_auto_init(void)
{
	char value[4];
	update_auto = !(cfg_get("update_check", value, sizeof(value)) &&
	                strcmp(value, "0") == 0);
	view_settings_set_value(SETTINGS_ID_UPDATE_AUTO, update_auto);
	top_update_set(&update_info);
}

/* The switch: kept at once; switched on with the tabs online and no
 * check this run yet, it checks soon. */
static void update_auto_set(bool on)
{
	update_auto = on;
	cfg_set_async("update_check", on ? "1" : "0");
	view_settings_set_value(SETTINGS_ID_UPDATE_AUTO, on);
	if (on && active_view == VIEW_TABS)
		update_schedule();
}
static void apply_setting(settings_id id, int value)
{
	switch (id) {
	case SETTINGS_ID_LANGUAGE:
		set_language((lang_id)value);
		break;
	case SETTINGS_ID_SOUND:
		set_sound(value == SETTINGS_SOUND_MONO);
		break;
	case SETTINGS_ID_AUTOSYNC:
		autosync_set(value != 0);
		break;
	case SETTINGS_ID_START_TAB:
		start_tab_set_option(value, true);
		break;
	case SETTINGS_ID_LID:
		lid_set(value);
		break;
	case SETTINGS_ID_STREAM_QUALITY:
		quality_set(id, value, true);
		break;
	case SETTINGS_ID_DOWNLOAD_QUALITY:
		quality_set(id, value, true);
		downloads_set_format(quality_format(download_quality));
		break;
	case SETTINGS_ID_LYRICS:
		lyrics_set(value != 0);
		break;
	case SETTINGS_ID_SLEEP_TIMER:
		sleep_timer_set(value);
		break;
	case SETTINGS_ID_STATUS_BAR:
		status_bar_set(value != 0);
		break;
	case SETTINGS_ID_UPDATE_AUTO:
		update_auto_set(value != 0);
		break;
	default:
		break;
	}
}

/* Connected from the tabs: what an online start does, without stopping
 * what plays. */
static void go_online(spotify_session *session)
{
	net_online = true;
	http_watch_bearer(session->library_token);
	library_token_reset();
	tabbar_set_offline(false);
	view_home_set_offline(false);
	view_detail_set_offline(false);
	cfg_set_async("username", session->username);
	account_start(session);
	/* A feed that failed when the connection went is fetched again; one
	 * that came in before is kept. */
	home_feed_start(session->host, session->library_token, session->username);
	home_feed_retry(session->host, session->library_token, session->username);
	view_results_idle();
	downloads_start(session->host, session->library_token, session->username,
	                downloads_open_ap);
	tabs_notice(STR_ONLINE_AGAIN, true);
	autosync_start();
	update_schedule();
}

/* The connection went while the tabs ran online: they look and behave as
 * after an offline start, and what plays from the card goes on. */
static void go_offline(spotify_session *session)
{
	session_set_offline(session);
	net_online = false;
	player_give_up();
	tabbar_set_offline(true);
	view_home_set_offline(true);
	view_detail_set_offline(true);
	/* A search in flight shows the same advice when it ends. */
	if (!search_running())
		view_results_error(STR_OFFLINE_SEARCH);
	/* The track it was downloading goes back to the queue, to wait. */
	downloads_stop();
	downloads_start(session->host, session->library_token, session->username,
	                NULL);
	tabs_notice(STR_OFFLINE_LOST, false);
}

/* Online, Wi-Fi is asked about once a second (ACU answers at once). */
#define WIFI_CHECK_FRAMES 60

/* Wi-Fi missing just after a sleep is the sleep's doing, not a lost
 * connection: the console joins it again by itself (power_wifi_settling).
 * Only if it is still missing after that do the tabs go offline. */
static bool connection_lost(void)
{
	static int frames;
	static bool woke;
	static u64 woke_at;
	if (ui_take_woke()) {
		woke = true;
		woke_at = osGetTime();
	}
	if (!net_online || ++frames < WIFI_CHECK_FRAMES)
		return false;
	frames = 0;
	if (!wifi_down())
		return false;
	return !power_wifi_settling(woke, osGetTime(), woke_at);
}

/* How long the second START that leaves the app may take: about what the
 * bubble that asks for it stays up. */
#define EXIT_CONFIRM_MS 2000

/* The app once the session is up: one loop for every tab, so the audio
 * keeps playing while the user moves between them. */
static tabs_exit run_tabs(spotify_session *session, bool still_offline)
{
	active_view = VIEW_TABS;
	view_settings_reset();
	net_online = session->online;
	tabbar_set_offline(!net_online);
	view_home_set_offline(!net_online);
	view_detail_set_offline(!net_online);
	http_watch_bearer(session->library_token);
	/* The service's text may be in any script from here on; the fonts
	 * have had the whole sign-in to load. */
	ui_font_wait();
	account_start(session);
	/* The app opens on the tab chosen in Settings; coming back from
	 * reconnecting or pairing, and offline, where Home says why, on
	 * Home. */
	app_tab first = !tabs_started && !still_offline
	                ? (start_on_last ? last_tab() : start_tab) : TAB_HOME;
	tabs_started = true;
	queue_restore(session);
	/* Not from whatever tab the session before ended on. */
	active_tab = TAB_HOME;
	player_from = TAB_HOME;
	tabbar_reset(first);
	/* In the background: the home tab shows its skeleton meanwhile.
	 * Offline it shows the downloads, and searching says it cannot. */
	if (net_online) {
		home_feed_start(session->host, session->library_token,
		                session->username);
		view_results_idle();
	} else {
		view_results_error(STR_OFFLINE_SEARCH);
	}
	downloads_session = session;
	/* Offline the engine gets no host: it keeps the index for playing and
	 * downloads nothing. */
	downloads_start(session->host, session->library_token, session->username,
	                net_online ? downloads_open_ap : NULL);
	autosync_start();
	update_schedule();
	switch_tab(first);
	if (still_offline)
		view_home_notice(STR_OFFLINE_STILL, false);
	u64 exit_until = 0;   /* until when a START leaves */
	for (;;) {
		hidScanInput();
		u32 down = keys_down();
		u32 held = hidKeysHeld();
		u32 up = hidKeysUp();
		/* A second press while the bubble that asks for it is up. */
		if (down & KEY_START) {
			if (osGetTime() < exit_until)
				return TABS_EXIT;
			exit_until = osGetTime() + EXIT_CONFIRM_MS;
			tabs_notice(STR_EXIT_CONFIRM, true);
		}

		headphones_poll();
		/* The audio first: the DSP's cushion is ~370 ms. */
		player_pump();
		/* The lists mark the track that loads or plays. */
		player_phase phase = player_phase_now();
		track_list_set_playing(phase == PLAYER_PHASE_LOADING ||
		                       phase == PLAYER_PHASE_PLAYING
		                       ? player_track()->uri : "");
		sleep_timer_poll();
		library_token_poll(session);
		/* Radios and playlist pages come from the network. */
		if (net_online)
			queue_feed_tick(session);
		/* Below the player: quiet while it prepares a track or downloads
		 * the one that plays. */
		bool fetching, fetched;
		player_download_state(&fetching, &fetched);
		downloads_poll(dl_player_busy(player_preparing(), fetching,
		                              fetched));
		str_id dl_notice = downloads_take_notice();
		if (dl_notice != STR_COUNT)
			tabs_notice(dl_notice, false);
		account_poll();
		update_poll();
		if (connection_lost())
			go_offline(session);
		switch (reconnect_poll(session)) {
		case RECONNECT_ONLINE:
			go_online(session);
			break;
		case RECONNECT_OFFLINE:
			tabs_notice(STR_OFFLINE_STILL, false);
			break;
		case RECONNECT_RESTART:
			return TABS_RECONNECT;
		default:
			break;
		}
		search_poll();
		details_poll(active_tab, session->host, session->library_token,
		             session->username);
		autosync_poll();
#ifdef APP_DEBUG
		trace_artist(details_top(active_tab));
#endif
		home_feed_poll();
		/* Not stopped on leaving the tab: it only fetches the rows on
		 * screen and the next ones anyway. */
		view_results_allow_thumbs(!player_preparing());

		int next = tabbar_update(down, held, up);
		if (next >= 0) {
			/* The button that switched tabs is spent. */
			down &= ~(u32)(KEY_L | KEY_R | KEY_ZL | KEY_ZR);
			if (next != (int)active_tab)
				switch_tab((app_tab)next);
		}

		if (details_active(active_tab)) {
			detail_input(session, down);
		} else switch (active_tab) {
		case TAB_HOME:
			switch (view_home_update(down)) {
			case HOME_ACTION_SEARCH:
				/* Offline the Search tab says why it cannot. */
				if (net_online)
					keyboard_search(session, home_query);
				else
					switch_tab(TAB_SEARCH);
				break;
			case HOME_ACTION_RECONNECT:
				try_reconnect();
				break;
			case HOME_ACTION_OPEN:
				/* On Home's own stack: L/R and back find it as left. The
				 * Downloads tile opens the card's, with no network. */
				if (strcmp(view_home_selected_uri(), DL_HOME_URI) == 0)
					details_open_downloads(TAB_HOME);
				else
					details_open_playlist(TAB_HOME,
					                      view_home_selected_uri());
				switch_tab(TAB_HOME);
				break;
			case HOME_ACTION_RETRY:
				home_feed_retry(session->host, session->library_token,
				                session->username);
				break;
			case HOME_ACTION_LANGUAGE:
				/* The view shows the new language by itself. */
				switch_language();
				break;
			default:
				break;
			}
			break;
		case TAB_SEARCH: {
			/* Feedback only while searching: cancelling is decided
			 * here. */
			results_action action = view_results_update(down);
			if ((down & KEY_B) && search_cancel())
				view_results_cancelling();
			switch (action) {
			case RESULTS_ACTION_OPEN:
				open_result(session);
				break;
			case RESULTS_ACTION_DETAIL:
				open_result_detail();
				break;
			case RESULTS_ACTION_BACK:
				switch_tab(TAB_HOME);
				break;
			case RESULTS_ACTION_CLOSE:
				/* Back to before the results: the button and the
				 * recent searches. */
				view_results_idle();
				break;
			case RESULTS_ACTION_RECENT:
				snprintf(home_query, sizeof(home_query), "%s",
				         view_results_recent_query());
				if (home_query[0] && net_online)
					search_start(session, home_query);
				break;
			case RESULTS_ACTION_NEW_SEARCH:
				if (net_online)
					keyboard_search(session, home_query);
				break;
			case RESULTS_ACTION_RETRY:
				/* Offline, Retry is retrying the connection. */
				if (!net_online) {
					try_reconnect();
					break;
				}
				search_start(session, home_query);
				break;
			case RESULTS_ACTION_LANGUAGE:
				switch_language();
				break;
			default:
				break;
			}
			break;
		}
		case TAB_PLAYER:
			if (queue_open) {
				queue_view_sync();
				switch (view_queue_update(down)) {
				case QUEUE_VIEW_PLAY:
					queue_jump(view_queue_track());
					break;
				case QUEUE_VIEW_REMOVE:
					queue_remove(view_queue_track());
					break;
				case QUEUE_VIEW_BACK:
					queue_open = false;
					switch_tab(TAB_PLAYER);
					break;
				case QUEUE_VIEW_LANGUAGE:
					switch_language();
					break;
				default:
					break;
				}
				break;
			}
			/* Plain lyrics, the Circle Pad (the D-pad is the volume). */
			if ((down & (KEY_CPAD_UP | KEY_CPAD_DOWN)) &&
			    lyrics_shows(lyrics_wanted, lyrics_setting,
			                 lyrics_feed_state()))
				top_lyrics_scroll((down & KEY_CPAD_UP) ? -1 : 1);
			switch (view_player_update(down)) {
			case PLAYER_ACTION_TOGGLE:
				player_toggle();
				break;
			case PLAYER_ACTION_PREV:
				player_previous();
				break;
			case PLAYER_ACTION_NEXT:
				player_skip(1);
				break;
			case PLAYER_ACTION_SHUFFLE:
				toggle_shuffle();
				break;
			case PLAYER_ACTION_REPEAT:
				queue_cycle_repeat();
				break;
			case PLAYER_ACTION_VOLUME_UP:
				set_playback_volume(player_volume() + 0.1f);
				break;
			case PLAYER_ACTION_VOLUME_DOWN:
				set_playback_volume(player_volume() - 0.1f);
				break;
			case PLAYER_ACTION_SEEK:
				player_seek(view_player_value());
				break;
			case PLAYER_ACTION_VOLUME_SET:
				set_playback_volume(view_player_value() / 1000.0f);
				break;
			case PLAYER_ACTION_BACK:
				switch_tab(player_from);
				break;
			case PLAYER_ACTION_LANGUAGE:
				switch_language();
				break;
			case PLAYER_ACTION_OPEN_TRACK:
				open_playing_detail(DETAIL_TRACK);
				break;
			case PLAYER_ACTION_OPEN_ARTIST:
				open_playing_detail(DETAIL_ARTIST);
				break;
			case PLAYER_ACTION_OPEN_ALBUM:
				open_playing_detail(DETAIL_ALBUM);
				break;
			case PLAYER_ACTION_DOWNLOAD:
				download_playing();
				break;
			case PLAYER_ACTION_LYRICS:
				lyrics_press();
				break;
			case PLAYER_ACTION_OPEN_QUEUE:
				queue_open = true;
				view_queue_open();
				break;
			default:
				break;
			}
			break;
		default: {
			if (view_settings_in_manager()) {
				dlv_action action = view_downloads_update(down);
				switch (action) {
				case DLV_ACTION_BACK:
					view_settings_close_manager();
					break;
				case DLV_ACTION_LANGUAGE:
					switch_language();
					break;
				case DLV_ACTION_OPEN_TRACK:
				case DLV_ACTION_OPEN_COLLECTION:
					open_from_manager(action);
					break;
				default:
					break;
				}
				break;
			}
			/* The notes open take the D-pad, A and B. */
			update_notes_input(&down);
			settings_event ev = view_settings_update(down);
			/* The page they belong to went (its header was tapped). */
			if (!view_settings_in_updates())
				update_close_notes();
			/* The manager's row opened it: it starts afresh. */
			if (view_settings_in_manager())
				view_downloads_enter();
			switch (ev.kind) {
			case SETTINGS_EVENT_LANGUAGE:
				/* The language row shows the new one by itself. */
				switch_language();
				break;
			case SETTINGS_EVENT_SET:
				apply_setting(ev.id, ev.value);
				break;
			case SETTINGS_EVENT_RUN:
				if (ev.id == SETTINGS_ID_RECONNECT) {
					/* Offline it connects without leaving the tabs. */
					if (!net_online) {
						try_reconnect();
						break;
					}
					return TABS_RECONNECT;
				}
				if (ev.id == SETTINGS_ID_PAIR)
					return TABS_PAIR;
				if (ev.id == SETTINGS_ID_CLEAR_SEARCHES)
					recent_clear();
				if (ev.id == SETTINGS_ID_UPDATE_CHECK)
					update_start(true);
				if (ev.id == SETTINGS_ID_UPDATE_NOTES)
					update_open_notes();
				break;
			case SETTINGS_EVENT_BACK:
				switch_tab(TAB_HOME);
				break;
			default:
				break;
			}
			break;
		}
		}

		frame();
		if (!aptMainLoop())
			return TABS_EXIT;
	}
}

/* --- Account ------------------------------------------------------------- */

/* The account signed in, for the Settings top screen (top_about.h): the
 * username from the session; the name and the picture from spclient's
 * profile view; the plan and the country from the Web API's /v1/me, which
 * is rate-limited hard and often says no. Fetched once per session in the
 * background and kept in the config ("profile", "profile_art") so it shows
 * at once on the next start, and stays when a request fails. */
#define PROFILE_SEP '\x1f'

typedef struct {
	char host[128];
	char library_token[1024];
	char username[128];
	char oauth_token[1280];    /* empty: no /v1/me */
	sp_profile profile;
	int result;
} profile_job;
static profile_job profile;
static worker profile_task;

static void profile_worker(void *arg)
{
	profile_job *job = arg;
	char error[96];
	sp_profile view, me;
	bool got_view = sp_user_profile_view(job->host, job->library_token,
	                                     job->username, &view, error,
	                                     sizeof(error)) == 0;
	bool got_me = job->oauth_token[0] &&
	              sp_user_profile(job->oauth_token, &me, error,
	                              sizeof(error), NULL) == 0;
	/* The profile view first for what both have. */
	sp_profile *out = &job->profile;
	if (got_me)
		*out = me;
	if (got_view) {
		if (view.display_name[0])
			memcpy(out->display_name, view.display_name,
			       sizeof(out->display_name));
		if (view.art[0])
			memcpy(out->art, view.art, sizeof(out->art));
	}
	job->result = got_view || got_me ? 0 : -1;
	secure_clear(job->library_token, sizeof(job->library_token));
	secure_clear(job->oauth_token, sizeof(job->oauth_token));
}

/* "name<SEP>product<SEP>country" back into the account. */
static void account_load_cached(void)
{
	char value[192];
	if (!cfg_get("profile", value, sizeof(value)))
		return;
	char *fields[3] = { value, NULL, NULL };
	for (int i = 1; i < 3; i++) {
		char *sep = fields[i - 1] ? strchr(fields[i - 1], PROFILE_SEP)
		                          : NULL;
		if (sep) {
			*sep = '\0';
			fields[i] = sep + 1;
		}
	}
	/* Written by account_poll from fields of these sizes. */
	snprintf(account.display_name, sizeof(account.display_name), "%.*s",
	         (int)sizeof(account.display_name) - 1, fields[0]);
	snprintf(account.product, sizeof(account.product), "%s",
	         fields[1] ? fields[1] : "");
	snprintf(account.country, sizeof(account.country), "%s",
	         fields[2] ? fields[2] : "");
}

static void account_set_art(const char *url)
{
	if (strcmp(url, account_art_url) == 0)
		return;
	snprintf(account_art_url, sizeof(account_art_url), "%s", url);
	artwork_request(&account_art, account_art_url);
}

/* With the tabs: what the config kept, then /v1/me in the background when
 * the session's token is still good. */
static void account_start(const spotify_session *session)
{
	unsigned serial = account.serial;
	memset(&account, 0, sizeof(account));
	account.serial = serial + 1;
	snprintf(account.username, sizeof(account.username), "%s",
	         session->username);
	account_load_cached();
	char art[80];
	account_set_art(cfg_load_profile_art(art, sizeof(art)) ? art : "");
	top_set_account(&account, &account_art);

	if (worker_running(&profile_task) || !session->username[0] || !session->online)
		return;
	memset(&profile, 0, sizeof(profile));
	snprintf(profile.host, sizeof(profile.host), "%s", session->host);
	snprintf(profile.library_token, sizeof(profile.library_token), "%s",
	         session->library_token);
	snprintf(profile.username, sizeof(profile.username), "%s",
	         session->username);
	/* /v1/me only with a token that is still good: renewing it is the
	 * player's business. */
	session_oauth_fresh((spotify_session *)session, profile.oauth_token,
	                    sizeof(profile.oauth_token));
	if (!worker_start(&profile_task, profile_worker, &profile, 16 * 1024))
		secure_clear(&profile, sizeof(profile));
}

/* Once per frame: takes a finished profile in, and keeps it. */
static void account_poll(void)
{
	if (!worker_poll(&profile_task))
		return;
	if (profile.result != 0)
		return;   /* the cached answer stays */
	/* Only what came: a field the requests did not bring (/v1/me said
	 * no) keeps the value kept from before. */
	const sp_profile *p = &profile.profile;
	if (p->display_name[0])
		snprintf(account.display_name, sizeof(account.display_name), "%s",
		         p->display_name);
	if (p->product[0])
		snprintf(account.product, sizeof(account.product), "%s",
		         p->product);
	if (p->country[0])
		snprintf(account.country, sizeof(account.country), "%s",
		         p->country);
	account.serial++;
	char value[192];
	snprintf(value, sizeof(value), "%s%c%s%c%s", account.display_name,
	         PROFILE_SEP, account.product, PROFILE_SEP, account.country);
	cfg_set_async("profile", value);
	if (p->art[0]) {
		cfg_set_async("profile_art", p->art);
		account_set_art(p->art);
	}
}

/* Leaving the tabs: the next session may be another account. */
static void account_stop(void)
{
	worker_join(&profile_task);
	secure_clear(&profile, sizeof(profile));
	unsigned serial = account.serial;
	secure_clear(&account, sizeof(account));
	account.serial = serial + 1;
	account_set_art("");
}

/* Leaving the tabs: no audio, search, details or thumbnails survive the
 * session. */
static void stop_tabs(void)
{
	/* Every worker's network wait fails within TLS_ABORT_SLICE_MS, so the
	 * joins below take a moment, not a whole connection's timeout. */
	reconnect_stop();
	/* Before the player forgets them: the tab, and the queue with the point
	 * it was at. */
	if (active_view == VIEW_TABS) {
		cfg_set_async("last_tab", tab_names[active_tab]);
		queue_save();
	}
	tls_set_abort(true);
	update_stop();
	update_close_notes();
	announce_hide();
	player_stop();
	search_stop();
	details_stop();
	queue_feed_stop();
	home_feed_stop();
	downloads_stop_wait();
	downloads_session = NULL;
	library_token_stop();
	account_stop();
	lyrics_feed_stop();
	/* Waits: after this the session, TLS and sockets may go away, and a
	 * thumbnail request still in flight would use them freed. */
	thumbs_wait();
	tls_set_abort(false);
	active_view = VIEW_LOGIN;
}

/* --- Without a connection ---------------------------------------------- */




/* The start-up error until the user picks: Retry (A) with the stored
 * credential, Pair (Y) again, or Exit (START). A fatal error (no network
 * to retry with) only exits. Closing the app counts as Exit. */
static login_action run_error(const startup_error *error, bool fatal)
{
	active_view = VIEW_LOGIN;
	view_login_error(error->category, error->detail, fatal);
	while (aptMainLoop()) {
		hidScanInput();
		login_action action = view_login_update(hidKeysDown());
		if (action == LOGIN_ACTION_LANGUAGE)
			switch_language();
		else if (action == LOGIN_ACTION_RETRY ||
		         action == LOGIN_ACTION_PAIR ||
		         action == LOGIN_ACTION_EXIT)
			return action;
		frame();
	}
	return LOGIN_ACTION_EXIT;
}

int main(int argc, char **argv)
{
	(void)argc;
	(void)argv;
	gfxInitDefault();
	/* New 3DS: 804 MHz and the L2 cache, which the .cia gets from its
	 * header and the .3dsx has to ask for. Nothing on an old 3DS. */
	osSetSpeedupEnable(true);
	/* Without romfs the logo falls back to the app name as text. */
	bool romfs_ready = R_SUCCEEDED(romfsInit());
	/* Without the renderer there is no way to show anything at all. */
	if (!ui_init()) {
		if (romfs_ready)
			romfsExit();
		gfxExit();
		return 1;
	}
	ptmu_ready = R_SUCCEEDED(ptmuInit());
	status_pct_ready = sys3ds_battery_pct_init();
	lcd_ready = R_SUCCEEDED(gspLcdInit());
	if (lcd_ready)
		gspLcdExit();
	ndm_ready = R_SUCCEEDED(ndmuInit());
	/* Now, with the lid surely open; a failure is retried, and reported,
	 * on the first play. */
	audio_open();
	/* Without icons, thumbnails or the logo the views still work, just
	 * without them. */
	icons_init();
	/* Before any worker that fills it: the thumbnails, the covers. */
	art_cache_init();
	thumbs_init();
	if (romfs_ready)
		logo_load();
	/* After the logo: the loader mounts the fonts' archive beside romfs.
	 * Korean and Chinese, in the background while the session starts. */
	ui_font_start();
	if (!view_home_init() || !view_results_init() ||
	    !view_player_init() || !view_queue_init() ||
	    !view_settings_init() || !view_login_init() ||
	    !view_detail_init() || !view_downloads_init() || !top_init() ||
	    !announce_init()) {
		announce_exit();
		top_exit();
		view_detail_exit();
		view_login_exit();
		view_settings_exit();
		view_downloads_exit();
		view_queue_exit();
		view_player_exit();
		view_results_exit();
		view_home_exit();
		logo_free();
		thumbs_exit();
		icons_exit();
		ui_font_exit();
		ui_exit();
		if (romfs_ready)
			romfsExit();
		gfxExit();
		return 1;
	}
	cfg_set_path(NULL);
	language_init();
	shuffle_init();
	lyrics_init();
	repeat_init();
	autosync_init();
	status_bar_init();
	sound_init();
	lid_init();
	start_tab_init();
	update_auto_init();
	quality_init();
	recent_init();
	volume_init();
	hidSetRepeatParameters(NAV_REPEAT_DELAY, NAV_REPEAT_INTERVAL);

	u32 *soc_buffer = memalign(0x1000, SOC_BUFFER);
	bool soc_ready = false;
	bool ps_ready = false;
	bool tls_ready = false;
	startup_error error = {0};
	spotify_session session = {0};

	/* Sockets and TLS: without them only the downloads can play. */
	net_ready = true;
	if (!soc_buffer || R_FAILED(socInit(soc_buffer, SOC_BUFFER))) {
		error.category = STR_CAT_NO_NETWORK;
		snprintf(error.detail, sizeof(error.detail), "%s",
		         tr(STR_CHECK_WIFI_CONNECTED));
		net_ready = false;
	} else {
		soc_ready = true;
	}
	if (R_FAILED(psInit())) {
		error.category = STR_CAT_PS_INIT;
		snprintf(error.detail, sizeof(error.detail), "%s",
		         tr(STR_PS_ENTROPY));
		goto failed;
	}
	ps_ready = true;
	session_locks_init();
	/* The index loads while the session starts. */
	downloads_init();

	if (net_ready) {
		int rc = tls_global_init();
		if (rc != 0) {
			char reason[128];
			tls_strerror(rc, reason, sizeof(reason));
			error.category = STR_CAT_TLS_INIT;
			snprintf(error.detail, sizeof(error.detail), "%s", reason);
			net_ready = false;
		} else {
			tls_ready = true;
		}
	}
	/* Nothing to start with: no network, and no account to play the
	 * downloads of. */
	if (!net_ready && !credential_stored())
		goto failed;

	bool force_pair = false;
	/* The last tabs asked to connect again: offline once more, they say
	 * so. */
	bool reconnecting = false;
	for (;;) {
		login_result login_state;
		if (!force_pair && credential_stored() &&
		    (!net_ready || wifi_down())) {
			/* No Wi-Fi: straight to the downloads, no timeouts. */
			login_state = LOGIN_OFFLINE;
		} else {
			login_state = run_login(force_pair, &session, &error);
			if (login_state == LOGIN_FAILED && !force_pair &&
			    credential_stored() &&
			    login_error_allows_offline(error.category, error.transport))
				login_state = LOGIN_OFFLINE;
		}
		if (login_state == LOGIN_QUIT)
			goto done;
		if (login_state == LOGIN_READY || login_state == LOGIN_OFFLINE) {
			if (login_state == LOGIN_OFFLINE) {
				offline_session(&session);
			} else {
				session.online = true;
				/* For the next start without a connection. */
				cfg_set_async("username", session.username);
			}
			tabs_exit result = run_tabs(&session,
			                            login_state == LOGIN_OFFLINE &&
			                            reconnecting);
			/* Reconnecting or pairing starts a new session from
			 * scratch: nothing of this one survives. */
			stop_tabs();
			secure_clear(&session, sizeof(session));
			if (result == TABS_EXIT)
				goto done;
			force_pair = result == TABS_PAIR;
			reconnecting = result == TABS_RECONNECT;
		} else {
			reconnecting = false;
			secure_clear(&session, sizeof(session));
			login_action choice = run_error(&error, false);
			if (choice == LOGIN_ACTION_EXIT)
				goto done;
			force_pair = choice == LOGIN_ACTION_PAIR;
		}
	}

failed:
	run_error(&error, true);

done:
	volume_save();
	/* The preferences still queued (cfg_set_async) reach the card. */
	cfg_flush();
	stop_tabs();
	/* The downloads index's last changes, before PS (its keys) goes. */
	if (ps_ready)
		downloads_exit();
	artwork_close(&cover_art);
	artwork_close(&detail_art);
	artwork_close(&account_art);
	artwork_forget_kept();
	secure_clear(&session, sizeof(session));
	search_forget();
	secure_clear(playback_queue, sizeof(playback_queue));
	if (tls_ready)
		tls_global_exit();
	if (ps_ready)
		psExit();
	if (soc_ready)
		socExit();
	free(soc_buffer);
	announce_exit();
	top_exit();
	view_detail_exit();
	view_login_exit();
	view_settings_exit();
	view_downloads_exit();
	view_queue_exit();
	view_player_exit();
	view_results_exit();
	view_home_exit();
	logo_free();
	thumbs_exit();
	/* After the thumbnails' worker and the covers' (artwork_close). */
	art_cache_exit();
	icons_exit();
	if (screens_dark)
		set_backlights(true);
	audio_close();
	wifi_hold(false);
	if (ndm_ready)
		ndmuExit();
	aptSetSleepAllowed(true);
	sys3ds_battery_pct_exit();
	if (ptmu_ready)
		ptmuExit();
	ui_font_exit();
	ui_exit();
	if (romfs_ready)
		romfsExit();
	osSetSpeedupEnable(false);
	gfxExit();
	return 0;
}
