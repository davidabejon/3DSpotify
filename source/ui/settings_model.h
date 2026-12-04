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
	SETTINGS_ID_COUNT
} settings_id;

typedef struct {
	settings_id id;
	settings_kind kind;
	str_id label;
	/* What it does, on the top screen; STR_COUNT for nothing. */
	str_id desc;
	/* A category's icon (icons_data.h); 0 for any other row. */
	int icon;
	/* Where a category or a navigation row leads. */
	settings_page target;
	/* An action that stops the music asks for a second A while it would
	 * (view_settings_set_value says when), with this bubble; STR_COUNT
	 * for one that never asks. */
	str_id confirm;
} settings_entry;

/* The most rows a page has, the pickers' included: the view keeps a text
 * and a press for each. */
#define SETTINGS_PAGE_MAX 8

static const settings_entry settings_root_entries[] = {
	{ SETTINGS_ID_CAT_GENERAL, SETTINGS_KIND_CATEGORY,
	  STR_SETTINGS_CAT_GENERAL, STR_COUNT, ICON_SLIDERS,
	  SETTINGS_PAGE_GENERAL, STR_COUNT },
	{ SETTINGS_ID_CAT_PLAYBACK, SETTINGS_KIND_CATEGORY,
	  STR_SETTINGS_CAT_PLAYBACK, STR_COUNT, ICON_SPEAKER,
	  SETTINGS_PAGE_PLAYBACK, STR_COUNT },
	{ SETTINGS_ID_CAT_DOWNLOADS, SETTINGS_KIND_CATEGORY,
	  STR_SETTINGS_DOWNLOADS, STR_COUNT, ICON_DOWNLOAD,
	  SETTINGS_PAGE_DOWNLOADS, STR_COUNT },
	{ SETTINGS_ID_CAT_ACCOUNT, SETTINGS_KIND_CATEGORY,
	  STR_SETTINGS_CAT_ACCOUNT, STR_COUNT, ICON_USER,
	  SETTINGS_PAGE_ACCOUNT, STR_COUNT },
};

static const settings_entry settings_general_entries[] = {
	{ SETTINGS_ID_LANGUAGE, SETTINGS_KIND_CHOICE, STR_SETTINGS_LANGUAGE,
	  STR_SETTINGS_DESC_LANGUAGE, 0, SETTINGS_PAGE_ROOT, STR_COUNT },
};

static const settings_entry settings_playback_entries[] = {
	{ SETTINGS_ID_SOUND, SETTINGS_KIND_CHOICE, STR_SETTINGS_SOUND,
	  STR_SETTINGS_DESC_SOUND, 0, SETTINGS_PAGE_ROOT, STR_COUNT },
};

static const settings_entry settings_downloads_entries[] = {
	{ SETTINGS_ID_MANAGER, SETTINGS_KIND_NAV, STR_SETTINGS_MANAGER,
	  STR_SETTINGS_DESC_MANAGER, 0, SETTINGS_PAGE_MANAGER, STR_COUNT },
	{ SETTINGS_ID_AUTOSYNC, SETTINGS_KIND_TOGGLE, STR_SETTINGS_AUTOSYNC,
	  STR_SETTINGS_DESC_AUTOSYNC, 0, SETTINGS_PAGE_ROOT, STR_COUNT },
};

static const settings_entry settings_account_entries[] = {
	{ SETTINGS_ID_RECONNECT, SETTINGS_KIND_ACTION, STR_SETTINGS_RECONNECT,
	  STR_SETTINGS_DESC_RECONNECT, 0, SETTINGS_PAGE_ROOT,
	  STR_SETTINGS_CONFIRM_RECONNECT },
	{ SETTINGS_ID_PAIR, SETTINGS_KIND_ACTION, STR_SETTINGS_PAIR,
	  STR_SETTINGS_DESC_PAIR, 0, SETTINGS_PAGE_ROOT,
	  STR_SETTINGS_CONFIRM_PAIR },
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

/* Sound: the value is 0 for stereo, 1 for mono. Language: the lang_id. */
enum { SETTINGS_SOUND_STEREO, SETTINGS_SOUND_MONO, SETTINGS_SOUND_COUNT };

static inline int settings_choice_count(settings_id id)
{
	switch (id) {
	case SETTINGS_ID_LANGUAGE:
		return LANG_COUNT;
	case SETTINGS_ID_SOUND:
		return SETTINGS_SOUND_COUNT;
	default:
		return 0;
	}
}

/* Option `i`'s name in the current language. A language is named in its
 * own, as in any language picker: a new one shows up by itself. */
static inline const char *settings_choice_label(settings_id id, int i)
{
	if (i < 0 || i >= settings_choice_count(id))
		return "";
	if (id == SETTINGS_ID_LANGUAGE)
		return lang_text((lang_id)i, STR_LANG_NAME);
	return tr(i == SETTINGS_SOUND_MONO ? STR_SETTINGS_MONO
	                                   : STR_SETTINGS_STEREO);
}

/* What option `i` does, for the top screen; STR_COUNT when it says
 * nothing of its own (the choice's then shows). */
static inline str_id settings_choice_desc(settings_id id, int i)
{
	if (id != SETTINGS_ID_SOUND || i < 0 || i >= SETTINGS_SOUND_COUNT)
		return STR_COUNT;
	return i == SETTINGS_SOUND_MONO ? STR_SETTINGS_DESC_MONO
	                                : STR_SETTINGS_DESC_STEREO;
}

#endif
