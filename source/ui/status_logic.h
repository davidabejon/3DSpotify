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

typedef struct {
	/* The wall clock, 24 h; -1 while unknown (nothing shows). */
	int hour, minute;
} status_sample;

/* An empty sample: nothing known yet. */
static inline status_sample status_sample_none(void)
{
	status_sample s = { -1, -1 };
	return s;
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

/* Whether `a` and `b` look the same on the bar: only what is drawn. */
static inline bool status_same(const status_sample *a, const status_sample *b)
{
	return a->hour == b->hour && a->minute == b->minute;
}

#endif
