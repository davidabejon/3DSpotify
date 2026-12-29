/* What main.c gives the modules split out of it: the screens it owns and
 * what is chosen there. Main thread only. */
#ifndef APP_H
#define APP_H

#include "lang.h"
#include "tabs_logic.h"

#include <stdbool.h>
#include <stddef.h>

/* Who owns the screens: the login view for the session start-up, pairing
 * and errors; the tabs once the session is up. */
typedef enum { VIEW_LOGIN, VIEW_TABS } screen_view;

extern screen_view active_view;
extern app_tab active_tab;
/* The tabs run with a session that reached Spotify. */
extern bool net_online;

/* Draws a frame if anything changed, else waits for VBlank. */
void frame(void);
void switch_tab(app_tab tab);
void switch_language(void);
/* A bubble on whichever view shows. */
void tabs_notice(str_id text, bool ok);
/* The file to stream, from the quality chosen (SP_FMT_OGG_*). */
int stream_format(void);
/* `query` on top of the recent searches. */
void recent_remember(const char *query);

static inline void secure_clear(void *data, size_t len)
{
	volatile unsigned char *p = data;
	while (len--)
		*p++ = 0;
}

#endif
