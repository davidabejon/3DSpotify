/* What the Settings tab holds, as data: its pages, the rows on each and
 * what kind of control every row is (docs/STYLES.md 7.8). Pure C with no
 * 3DS headers, tested in tests/native_logic_test.c.
 *
 * The view draws and runs any page by the kinds of its rows, so a new
 * option is a SETTINGS_ID_*, a row in its page's table, its texts in
 * lang_en.c and lang_es.c (and its options below, for a choice), and its
 * case in main.c. The values are not kept here: main.c hands them to the
 * view (view_settings.h). */
#ifndef SETTINGS_MODEL_H
#define SETTINGS_MODEL_H

#include "icons_data.h"
#include "lang.h"

#include <stdbool.h>
#include <stddef.h>

typedef enum {
	SETTINGS_PAGE_ROOT,
	SETTINGS_PAGE_GENERAL,
	SETTINGS_PAGE_PLAYBACK,
	SETTINGS_PAGE_DOWNLOADS,
	SETTINGS_PAGE_ACCOUNT,
	/* The installed version, the latest release and its notes: the top
	 * screen is top_update.h's. */
	SETTINGS_PAGE_UPDATES,
	/* The options of the choice it was opened from: no table, its rows
	 * come from settings_choice_*. */
	SETTINGS_PAGE_PICKER,
	/* The downloads manager (view_downloads.h), which draws and runs
	 * itself: no rows here. */
	SETTINGS_PAGE_MANAGER,
	SETTINGS_PAGE_COUNT
} settings_page;

typedef enum {
	SETTINGS_KIND_HEADER,     /* a section's title: never focused */
	SETTINGS_KIND_CATEGORY,   /* a root row: icon, name, summary, chevron */
	SETTINGS_KIND_NAV,        /* opens a page: its summary and a chevron */
	SETTINGS_KIND_CHOICE,     /* one of a few options: its value, chevron */
	SETTINGS_KIND_TOGGLE,     /* on or off: a switch */
	SETTINGS_KIND_ACTION,     /* does something: nothing on the right */
	SETTINGS_KIND_RADIO       /* an option of a picker: a check if chosen */
} settings_kind;

typedef enum {
	SETTINGS_ID_NONE,
	SETTINGS_ID_CAT_GENERAL,
	SETTINGS_ID_CAT_PLAYBACK,
	SETTINGS_ID_CAT_DOWNLOADS,
	SETTINGS_ID_CAT_ACCOUNT,
	SETTINGS_ID_LANGUAGE,
	SETTINGS_ID_SOUND,
	SETTINGS_ID_MANAGER,
	SETTINGS_ID_AUTOSYNC,
	SETTINGS_ID_RECONNECT,
	SETTINGS_ID_PAIR,
	SETTINGS_ID_START_TAB,
	SETTINGS_ID_LID,
	SETTINGS_ID_CLEAR_SEARCHES,
	SETTINGS_ID_STREAM_QUALITY,
	SETTINGS_ID_LYRICS,
	SETTINGS_ID_DOWNLOAD_QUALITY,
	SETTINGS_ID_SLEEP_TIMER,
	SETTINGS_ID_STATUS_BAR,
	SETTINGS_ID_CAT_UPDATES,
	SETTINGS_ID_UPDATE_CHECK,
	SETTINGS_ID_UPDATE_NOTES,
	SETTINGS_ID_UPDATE_AUTO,
	SETTINGS_ID_COUNT
} settings_id;

typedef struct {
	settings_id id;
	settings_kind kind;
	str_id label;
	/* What it does, on the top screen; STR_COUNT for nothing. A
	 * category's is what it holds, under its name on the root, for one
	 * with no state worth showing there instead. */
	str_id desc;
	/* A category's icon (icons_data.h); 0 for any other row. */
	int icon;
	/* Where a category or a navigation row leads. */
	settings_page target;
	/* An action that would undo something (stop the music, delete what
	 * cannot come back) asks for a second A while it would:
	 * view_settings_set_value says when, this is the bubble. STR_COUNT
	 * for one that never asks. */
	str_id confirm;
} settings_entry;

/* The most rows a page has, the pickers' included: the view keeps a text
 * and a press for each. */
#define SETTINGS_PAGE_MAX 8

static const settings_entry settings_root_entries[] = {
	{ SETTINGS_ID_CAT_GENERAL, SETTINGS_KIND_CATEGORY,
	  STR_SETTINGS_CAT_GENERAL, STR_SETTINGS_SUMMARY_GENERAL, ICON_SLIDERS,
	  SETTINGS_PAGE_GENERAL, STR_COUNT },
	{ SETTINGS_ID_CAT_PLAYBACK, SETTINGS_KIND_CATEGORY,
	  STR_SETTINGS_CAT_PLAYBACK, STR_SETTINGS_SUMMARY_PLAYBACK, ICON_SPEAKER,
	  SETTINGS_PAGE_PLAYBACK, STR_COUNT },
	{ SETTINGS_ID_CAT_DOWNLOADS, SETTINGS_KIND_CATEGORY,
	  STR_SETTINGS_DOWNLOADS, STR_COUNT, ICON_DOWNLOAD,
	  SETTINGS_PAGE_DOWNLOADS, STR_COUNT },
	{ SETTINGS_ID_CAT_ACCOUNT, SETTINGS_KIND_CATEGORY,
	  STR_SETTINGS_CAT_ACCOUNT, STR_COUNT, ICON_USER,
	  SETTINGS_PAGE_ACCOUNT, STR_COUNT },
	/* Its summary is the version and what the check found (main.c). */
	{ SETTINGS_ID_CAT_UPDATES, SETTINGS_KIND_CATEGORY,
	  STR_SETTINGS_CAT_UPDATES, STR_COUNT, ICON_INFO,
	  SETTINGS_PAGE_UPDATES, STR_COUNT },
};

static const settings_entry settings_general_entries[] = {
	{ SETTINGS_ID_LANGUAGE, SETTINGS_KIND_CHOICE, STR_SETTINGS_LANGUAGE,
	  STR_SETTINGS_DESC_LANGUAGE, 0, SETTINGS_PAGE_ROOT, STR_COUNT },
	{ SETTINGS_ID_START_TAB, SETTINGS_KIND_CHOICE, STR_SETTINGS_START_TAB,
	  STR_SETTINGS_DESC_START_TAB, 0, SETTINGS_PAGE_ROOT, STR_COUNT },
	{ SETTINGS_ID_STATUS_BAR, SETTINGS_KIND_TOGGLE, STR_SETTINGS_STATUS_BAR,
	  STR_SETTINGS_DESC_STATUS_BAR, 0, SETTINGS_PAGE_ROOT, STR_COUNT },
	{ SETTINGS_ID_LID, SETTINGS_KIND_CHOICE, STR_SETTINGS_LID,
	  STR_SETTINGS_DESC_LID, 0, SETTINGS_PAGE_ROOT, STR_COUNT },
	{ SETTINGS_ID_CLEAR_SEARCHES, SETTINGS_KIND_ACTION,
	  STR_SETTINGS_CLEAR_SEARCHES, STR_SETTINGS_DESC_CLEAR_SEARCHES, 0,
	  SETTINGS_PAGE_ROOT, STR_SETTINGS_CONFIRM_CLEAR_SEARCHES },
};

static const settings_entry settings_playback_entries[] = {
	{ SETTINGS_ID_SOUND, SETTINGS_KIND_CHOICE, STR_SETTINGS_SOUND,
	  STR_SETTINGS_DESC_SOUND, 0, SETTINGS_PAGE_ROOT, STR_COUNT },
	{ SETTINGS_ID_STREAM_QUALITY, SETTINGS_KIND_CHOICE,
	  STR_SETTINGS_STREAM_QUALITY, STR_SETTINGS_DESC_STREAM_QUALITY, 0,
	  SETTINGS_PAGE_ROOT, STR_COUNT },
	{ SETTINGS_ID_LYRICS, SETTINGS_KIND_TOGGLE, STR_SETTINGS_LYRICS,
	  STR_SETTINGS_DESC_LYRICS, 0, SETTINGS_PAGE_ROOT, STR_COUNT },
	{ SETTINGS_ID_SLEEP_TIMER, SETTINGS_KIND_CHOICE, STR_SETTINGS_SLEEP,
	  STR_SETTINGS_DESC_SLEEP, 0, SETTINGS_PAGE_ROOT, STR_COUNT },
};

static const settings_entry settings_downloads_entries[] = {
	{ SETTINGS_ID_MANAGER, SETTINGS_KIND_NAV, STR_SETTINGS_MANAGER,
	  STR_SETTINGS_DESC_MANAGER, 0, SETTINGS_PAGE_MANAGER, STR_COUNT },
	{ SETTINGS_ID_AUTOSYNC, SETTINGS_KIND_TOGGLE, STR_SETTINGS_AUTOSYNC,
	  STR_SETTINGS_DESC_AUTOSYNC, 0, SETTINGS_PAGE_ROOT, STR_COUNT },
	{ SETTINGS_ID_DOWNLOAD_QUALITY, SETTINGS_KIND_CHOICE,
	  STR_SETTINGS_DOWNLOAD_QUALITY, STR_SETTINGS_DESC_DOWNLOAD_QUALITY, 0,
	  SETTINGS_PAGE_ROOT, STR_COUNT },
};

static const settings_entry settings_account_entries[] = {
	{ SETTINGS_ID_RECONNECT, SETTINGS_KIND_ACTION, STR_SETTINGS_RECONNECT,
	  STR_SETTINGS_DESC_RECONNECT, 0, SETTINGS_PAGE_ROOT,
	  STR_SETTINGS_CONFIRM_RECONNECT },
	{ SETTINGS_ID_PAIR, SETTINGS_KIND_ACTION, STR_SETTINGS_PAIR,
	  STR_SETTINGS_DESC_PAIR, 0, SETTINGS_PAGE_ROOT,
	  STR_SETTINGS_CONFIRM_PAIR },
};

/* Asking now, reading the notes on the top screen (the D-pad scrolls
 * them), and whether to ask on every start. */
static const settings_entry settings_updates_entries[] = {
	{ SETTINGS_ID_UPDATE_CHECK, SETTINGS_KIND_ACTION,
	  STR_SETTINGS_UPDATE_CHECK, STR_SETTINGS_DESC_UPDATE_CHECK, 0,
	  SETTINGS_PAGE_ROOT, STR_COUNT },
	{ SETTINGS_ID_UPDATE_NOTES, SETTINGS_KIND_ACTION,
	  STR_SETTINGS_UPDATE_NOTES, STR_SETTINGS_DESC_UPDATE_NOTES, 0,
	  SETTINGS_PAGE_ROOT, STR_COUNT },
	{ SETTINGS_ID_UPDATE_AUTO, SETTINGS_KIND_TOGGLE,
	  STR_SETTINGS_UPDATE_AUTO, STR_SETTINGS_DESC_UPDATE_AUTO, 0,
	  SETTINGS_PAGE_ROOT, STR_COUNT },
};

#define SETTINGS_COUNT_OF(a) ((int)(sizeof(a) / sizeof((a)[0])))

/* The table of `page`, `*count` rows; NULL and 0 for the picker and the
 * manager, which have none. */
static inline const settings_entry *settings_page_entries(settings_page page,
                                                          int *count)
{
	const settings_entry *e = NULL;
	int n = 0;
	switch (page) {
	case SETTINGS_PAGE_ROOT:
		e = settings_root_entries;
		n = SETTINGS_COUNT_OF(settings_root_entries);
		break;
	case SETTINGS_PAGE_GENERAL:
		e = settings_general_entries;
		n = SETTINGS_COUNT_OF(settings_general_entries);
		break;
	case SETTINGS_PAGE_PLAYBACK:
		e = settings_playback_entries;
		n = SETTINGS_COUNT_OF(settings_playback_entries);
		break;
	case SETTINGS_PAGE_DOWNLOADS:
		e = settings_downloads_entries;
		n = SETTINGS_COUNT_OF(settings_downloads_entries);
		break;
	case SETTINGS_PAGE_ACCOUNT:
		e = settings_account_entries;
		n = SETTINGS_COUNT_OF(settings_account_entries);
		break;
	case SETTINGS_PAGE_UPDATES:
		e = settings_updates_entries;
		n = SETTINGS_COUNT_OF(settings_updates_entries);
		break;
	default:
		break;
	}
	if (count)
		*count = n;
	return e;
}

/* The row `id` wherever it is, and its page; NULL for none. */
static inline const settings_entry *settings_find(settings_id id,
                                                  settings_page *page)
{
	for (int p = 0; p < SETTINGS_PAGE_COUNT; p++) {
		int n;
		const settings_entry *e = settings_page_entries((settings_page)p, &n);
		for (int i = 0; i < n; i++)
			if (e[i].id == id) {
				if (page)
					*page = (settings_page)p;
				return &e[i];
			}
	}
	return NULL;
}

/* Where `id` is in its page's table, or -1. */
static inline int settings_index_of(settings_page page, settings_id id)
{
	int n;
	const settings_entry *e = settings_page_entries(page, &n);
	for (int i = 0; i < n; i++)
		if (e[i].id == id)
			return i;
	return -1;
}

/* The page's name, for its header: the label of the row that opens it. */
static inline str_id settings_page_title(settings_page page)
{
	int n;
	const settings_entry *e = settings_page_entries(SETTINGS_PAGE_ROOT, &n);
	for (int i = 0; i < n; i++)
		if (e[i].target == page)
			return e[i].label;
	return STR_COUNT;
}

/* --- The options of each choice ------------------------------------- */

/* The values: the option's index. Language: the lang_id. */
enum { SETTINGS_SOUND_STEREO, SETTINGS_SOUND_MONO, SETTINGS_SOUND_COUNT };
/* What closing the lid does with music on: the screens go dark and it
 * plays on, or the console sleeps as with any game. */
enum { SETTINGS_LID_PLAY, SETTINGS_LID_SLEEP, SETTINGS_LID_COUNT };
/* The tab the app opens on (main.c maps them to tabs_logic.h's). */
enum {
	SETTINGS_START_HOME,
	SETTINGS_START_SEARCH,
	SETTINGS_START_PLAYING,
	/* The one the app was closed on: what a clean install does. */
	SETTINGS_START_LAST,
	SETTINGS_START_COUNT
};

/* The audio's quality, streamed or downloaded: Vorbis at 96, 160 (the
 * default) or 320 kbps. */
enum {
	SETTINGS_QUALITY_LOW,
	SETTINGS_QUALITY_NORMAL,
	SETTINGS_QUALITY_HIGH,
	SETTINGS_QUALITY_COUNT
};
/* The sleep timer: off, a time, or the end of the track playing. Not
 * kept: every run starts with it off. */
enum {
	SETTINGS_SLEEP_OFF,
	SETTINGS_SLEEP_15,
	SETTINGS_SLEEP_30,
	SETTINGS_SLEEP_60,
	SETTINGS_SLEEP_TRACK,
	SETTINGS_SLEEP_COUNT
};

/* A choice's options: a name each and, if they say more than the choice,
 * a description each (NULL for none). */
typedef struct {
	settings_id id;
	int count;
	const str_id *labels;
	const str_id *descs;
} settings_options;

static const str_id settings_sound_labels[SETTINGS_SOUND_COUNT] = {
	STR_SETTINGS_STEREO, STR_SETTINGS_MONO
};
static const str_id settings_sound_descs[SETTINGS_SOUND_COUNT] = {
	STR_SETTINGS_DESC_STEREO, STR_SETTINGS_DESC_MONO
};
static const str_id settings_lid_labels[SETTINGS_LID_COUNT] = {
	STR_SETTINGS_LID_PLAY, STR_SETTINGS_LID_SLEEP
};
static const str_id settings_lid_descs[SETTINGS_LID_COUNT] = {
	STR_SETTINGS_DESC_LID_PLAY, STR_SETTINGS_DESC_LID_SLEEP
};
static const str_id settings_start_labels[SETTINGS_START_COUNT] = {
	STR_SETTINGS_TAB_HOME, STR_SETTINGS_TAB_SEARCH, STR_SETTINGS_TAB_PLAYING,
	STR_SETTINGS_TAB_LAST
};

static const str_id settings_quality_labels[SETTINGS_QUALITY_COUNT] = {
	STR_SETTINGS_QUALITY_LOW, STR_SETTINGS_QUALITY_NORMAL,
	STR_SETTINGS_QUALITY_HIGH
};
static const str_id settings_sleep_labels[SETTINGS_SLEEP_COUNT] = {
	STR_SETTINGS_OFF, STR_SETTINGS_SLEEP_15, STR_SETTINGS_SLEEP_30,
	STR_SETTINGS_SLEEP_60, STR_SETTINGS_SLEEP_TRACK
};

static const settings_options settings_option_tables[] = {
	{ SETTINGS_ID_SOUND, SETTINGS_SOUND_COUNT, settings_sound_labels,
	  settings_sound_descs },
	{ SETTINGS_ID_LID, SETTINGS_LID_COUNT, settings_lid_labels,
	  settings_lid_descs },
	{ SETTINGS_ID_START_TAB, SETTINGS_START_COUNT, settings_start_labels,
	  NULL },
	{ SETTINGS_ID_STREAM_QUALITY, SETTINGS_QUALITY_COUNT,
	  settings_quality_labels, NULL },
	{ SETTINGS_ID_DOWNLOAD_QUALITY, SETTINGS_QUALITY_COUNT,
	  settings_quality_labels, NULL },
	{ SETTINGS_ID_SLEEP_TIMER, SETTINGS_SLEEP_COUNT, settings_sleep_labels,
	  NULL },
};

/* `id`'s table of options; NULL for the language, whose options are the
 * languages, and for anything that is not a choice. */
static inline const settings_options *settings_options_of(settings_id id)
{
	for (int i = 0; i < SETTINGS_COUNT_OF(settings_option_tables); i++)
		if (settings_option_tables[i].id == id)
			return &settings_option_tables[i];
	return NULL;
}

static inline int settings_choice_count(settings_id id)
{
	if (id == SETTINGS_ID_LANGUAGE)
		return LANG_COUNT;
	const settings_options *o = settings_options_of(id);
	return o ? o->count : 0;
}

/* Option `i`'s name in the current language. A language is named in its
 * own, as in any language picker: a new one shows up by itself. */
static inline const char *settings_choice_label(settings_id id, int i)
{
	if (i < 0 || i >= settings_choice_count(id))
		return "";
	if (id == SETTINGS_ID_LANGUAGE)
		return lang_text((lang_id)i, STR_LANG_NAME);
	return tr(settings_options_of(id)->labels[i]);
}

/* What option `i` does, for the top screen; STR_COUNT when it says
 * nothing of its own (the choice's then shows). */
static inline str_id settings_choice_desc(settings_id id, int i)
{
	const settings_options *o = settings_options_of(id);
	if (!o || !o->descs || i < 0 || i >= o->count)
		return STR_COUNT;
	return o->descs[i];
}

#endif
