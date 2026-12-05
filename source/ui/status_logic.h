/* What the status bar shows (docs/STYLES.md 5.22), as data: what main.c
 * read from the console, and what of it reaches the screen. Pure C with no
 * 3DS headers, tested in tests/native_logic_test.c.
 *
 * main.c reads the console once a second while the bar shows
 * (STATUS_POLL_MS) and hands the sample to top_status.h, which asks for a
 * frame only when status_same says that what is drawn changed: in
 * practice once a minute. */
#ifndef STATUS_LOGIC_H
#define STATUS_LOGIC_H

#include <stdbool.h>

#define STATUS_POLL_MS 1000
/* The battery's percentage comes from the MCU over I2C, slower than ptm:
 * it is read this often. */
#define STATUS_PCT_MS 10000

/* The battery's look: on the background, or in a chip once it runs low
 * with no charger (`ambar`, then `coral`). */
typedef enum {
	STATUS_BATTERY_NONE,      /* unknown: not drawn */
	STATUS_BATTERY_NORMAL,
	STATUS_BATTERY_LOW,
	STATUS_BATTERY_CRITICAL,
} status_battery;

/* The thresholds: by percentage when the MCU gives it, else by ptm's
 * level (0..5). */
#define STATUS_PCT_LOW 20
#define STATUS_PCT_CRITICAL 10
#define STATUS_LEVEL_LOW 1
#define STATUS_LEVEL_CRITICAL 0
#define STATUS_LEVEL_MAX 5

/* The fill inside the battery icon, in whole pixels (status_layout.h). */
#define STATUS_BATTERY_FILL_W 8

/* The Wi-Fi's icon: the fan struck through without a connection, else one
 * to three arcs. */
typedef enum {
	STATUS_WIFI_NONE,         /* unknown: not drawn */
	STATUS_WIFI_OFF,
	STATUS_WIFI_1,
	STATUS_WIFI_2,
	STATUS_WIFI_3,
} status_wifi;

typedef struct {
	/* The wall clock, 24 h; -1 while unknown (nothing shows). */
	int hour, minute;
	/* ptm's level, 0..5, and the MCU's percentage, 0..100; -1 unknown. */
	int battery_level;
	int battery_pct;
	/* The charger is plugged in, charging or full. */
	bool adapter;
	/* The radio's strength, 0..3 (-1 unknown), and whether AC has a
	 * connection. */
	int wifi_bars;
	bool wifi_on;
	/* Headphones are in. */
	bool headset;
	/* The app's own state, on the left: the sleep timer (STATUS_SLEEP_*
	 * or the minutes left) and the downloads waiting. */
	int sleep;
	int downloads;
} status_sample;

/* The sleep timer on the bar: off, at the end of the track (the moon
 * alone), or the minutes left (> 0). */
#define STATUS_SLEEP_OFF (-1)
#define STATUS_SLEEP_TRACK 0

/* An empty sample: nothing known yet. */
static inline status_sample status_sample_none(void)
{
	status_sample s = { -1, -1, -1, -1, false, -1, false, false,
	                    STATUS_SLEEP_OFF, 0 };
	return s;
}

/* The whole minutes left until `deadline_ms`, rounded up: what the bar
 * and the sleep timer's row in Settings both say. 0 once it is due. */
static inline int status_minutes_left(unsigned long long deadline_ms,
                                      unsigned long long now_ms)
{
	if (now_ms >= deadline_ms)
		return 0;
	return (int)((deadline_ms - now_ms + 59999) / 60000);
}

/* The clock from time(NULL). The RTC holds local time and newlib has no
 * time zone, so the seconds since 1970 are the wall clock's: the hour and
 * the minute are what gmtime would say. A negative time is unknown. */
static inline void status_set_clock(status_sample *s, long long secs)
{
	if (secs < 0) {
		s->hour = s->minute = -1;
		return;
	}
	s->hour = (int)((secs / 3600) % 24);
	s->minute = (int)((secs / 60) % 60);
}

static inline bool status_battery_known(const status_sample *s)
{
	return s->battery_pct >= 0 || s->battery_level >= 0;
}

/* With the charger in it is never low: the bolt says it is filling. */
static inline status_battery status_battery_class(const status_sample *s)
{
	if (!status_battery_known(s))
		return STATUS_BATTERY_NONE;
	if (s->adapter)
		return STATUS_BATTERY_NORMAL;
	if (s->battery_pct >= 0)
		return s->battery_pct <= STATUS_PCT_CRITICAL ? STATUS_BATTERY_CRITICAL
		     : s->battery_pct <= STATUS_PCT_LOW ? STATUS_BATTERY_LOW
		     : STATUS_BATTERY_NORMAL;
	return s->battery_level <= STATUS_LEVEL_CRITICAL ? STATUS_BATTERY_CRITICAL
	     : s->battery_level <= STATUS_LEVEL_LOW ? STATUS_BATTERY_LOW
	     : STATUS_BATTERY_NORMAL;
}

/* How many of the STATUS_BATTERY_FILL_W pixels are filled, rounded; -1
 * while unknown. */
static inline int status_battery_fill(const status_sample *s)
{
	if (s->battery_pct >= 0) {
		int pct = s->battery_pct > 100 ? 100 : s->battery_pct;
		return (pct * STATUS_BATTERY_FILL_W + 50) / 100;
	}
	if (s->battery_level >= 0) {
		int level = s->battery_level > STATUS_LEVEL_MAX ? STATUS_LEVEL_MAX
		                                                : s->battery_level;
		return (level * STATUS_BATTERY_FILL_W + STATUS_LEVEL_MAX / 2) /
		       STATUS_LEVEL_MAX;
	}
	return -1;
}

/* The percentage as drawn: -1 when there is none to show. */
static inline int status_battery_pct_shown(const status_sample *s)
{
	return s->battery_pct > 100 ? 100 : s->battery_pct;
}

/* The Wi-Fi's icon. Connected with no bars (the strength can read 0 with
 * a connection up), one arc: only AC says when there is none. */
static inline status_wifi status_wifi_icon(const status_sample *s)
{
	if (s->wifi_bars < 0)
		return STATUS_WIFI_NONE;
	if (!s->wifi_on)
		return STATUS_WIFI_OFF;
	return s->wifi_bars >= 3 ? STATUS_WIFI_3
	     : s->wifi_bars == 2 ? STATUS_WIFI_2 : STATUS_WIFI_1;
}

/* Whether `a` and `b` look the same on the bar: only what is drawn. A new
 * second, or the level when the percentage shows instead, asks for no
 * frame. */
static inline bool status_same(const status_sample *a, const status_sample *b)
{
	return a->hour == b->hour && a->minute == b->minute &&
	       status_battery_class(a) == status_battery_class(b) &&
	       status_battery_fill(a) == status_battery_fill(b) &&
	       status_battery_pct_shown(a) == status_battery_pct_shown(b) &&
	       (status_battery_known(a) ? a->adapter : false) ==
	       (status_battery_known(b) ? b->adapter : false) &&
	       status_wifi_icon(a) == status_wifi_icon(b) &&
	       a->headset == b->headset && a->sleep == b->sleep &&
	       (a->downloads > 0 ? a->downloads : 0) ==
	       (b->downloads > 0 ? b->downloads : 0);
}

#endif
