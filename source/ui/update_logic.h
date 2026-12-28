/* Checking for a new version (docs/STYLES.md 7.8): what the app is, what
 * the latest release on GitHub is, and how the two compare. Pure C with no
 * 3DS headers, tested in tests/native_logic_test.c.
 *
 * The installed version comes from build.py (APP_VERSION, the same that
 * the .cia's title version carries) as APP_VERSION_STR. A release is
 * named by its tag: "v1.3.1", "v1.3" (a missing number counts as 0), or
 * "1.4.0-beta" (what follows the numbers is ignored: GitHub's "latest"
 * release is never a pre-release). Its notes are GitHub's Markdown, made
 * plain here for the top screen, which has no bold, no links and no
 * emoji in its fonts. */
#ifndef UPDATE_LOGIC_H
#define UPDATE_LOGIC_H

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#ifndef APP_VERSION_STR
/* A build without build.py (the host tests): no release is older. */
#define APP_VERSION_STR "0.0.0"
#endif

typedef struct {
	int major, minor, micro;
} app_version;

/* Reads "v1.3.1", "V1.3", "1" or "1.4.0-beta" into `out`. False for
 * anything that does not start with a number (after the optional "v"), or
 * whose numbers are absurd. */
static inline bool update_parse_version(const char *s, app_version *out)
{
	if (!s)
		return false;
	while (*s == ' ')
		s++;
	if (*s == 'v' || *s == 'V')
		s++;
	int parts[3] = { 0, 0, 0 };
	int n = 0;
	while (n < 3) {
		if (*s < '0' || *s > '9')
			return false;
		long v = 0;
		while (*s >= '0' && *s <= '9') {
			v = v * 10 + (*s++ - '0');
			if (v > 9999)
				return false;
		}
		parts[n++] = (int)v;
		if (*s != '.')
			break;
		s++;
	}
	/* What may follow: nothing, a pre-release or build suffix, a space. */
	if (*s && *s != '-' && *s != '+' && *s != ' ')
		return false;
	out->major = parts[0];
	out->minor = parts[1];
	out->micro = parts[2];
	return true;
}

/* <0, 0 or >0, as strcmp. */
static inline int update_version_cmp(app_version a, app_version b)
{
	if (a.major != b.major)
		return a.major < b.major ? -1 : 1;
	if (a.minor != b.minor)
		return a.minor < b.minor ? -1 : 1;
	if (a.micro != b.micro)
		return a.micro < b.micro ? -1 : 1;
	return 0;
}

/* Whether the release tagged `latest` is newer than `installed`. False
 * when either cannot be read: an unknown tag never nags. */
static inline bool update_is_newer(const char *latest, const char *installed)
{
	app_version l, i;
	return update_parse_version(latest, &l) &&
	       update_parse_version(installed, &i) &&
	       update_version_cmp(l, i) > 0;
}

/* --- What the check came to ------------------------------------------- */

typedef enum {
	UPDATE_IDLE,       /* not checked in this run */
	UPDATE_CHECKING,
	UPDATE_CURRENT,    /* the latest release is this one, or older */
	UPDATE_AVAILABLE,  /* a newer one is out */
	UPDATE_FAILED,     /* no answer, or one that could not be read */
	UPDATE_OFFLINE     /* no connection to ask with */
} update_state;

/* The release as the check found it, and how it compares. Kept by main.c,
 * drawn by top_update.h; `serial` moves whenever anything here does. */
#define UPDATE_TAG_MAX 32
#define UPDATE_DATE_MAX 16
#define UPDATE_NOTES_MAX 6144

typedef struct {
	update_state state;
	char tag[UPDATE_TAG_MAX];       /* "v1.4.0"; empty before an answer */
	char date[UPDATE_DATE_MAX];     /* "2026-12-20" */
	char notes[UPDATE_NOTES_MAX];   /* plain text, lines split by '\n' */
	unsigned serial;
} update_status;

/* "v1.3.1" for the installed version, as releases are tagged. */
static inline const char *update_installed(void)
{
	return "v" APP_VERSION_STR;
}

/* The mark on the Settings tab (STYLES.md 5.12): the release tagged `tag`
 * is newer than `installed`, and it is not `seen`, the tag the Updates
 * page last showed. A tag not known yet ("") never marks. */
static inline bool update_unseen(const char *tag, const char *installed,
                                 const char *seen)
{
	return update_is_newer(tag, installed) && strcmp(tag, seen) != 0;
}

/* --- Release notes ---------------------------------------------------- */

/* The length of the UTF-8 sequence that starts with `c` (1 for a stray
 * continuation byte, so a broken text still moves on). */
static inline size_t update_utf8_len(unsigned char c)
{
	return c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
}

/* The code point of the sequence at `p`, `n` bytes. */
static inline unsigned long update_utf8_cp(const unsigned char *p, size_t n)
{
	switch (n) {
	case 2:
		return ((p[0] & 0x1Fu) << 6) | (p[1] & 0x3Fu);
	case 3:
		return ((p[0] & 0x0Fu) << 12) | ((p[1] & 0x3Fu) << 6) |
		       (p[2] & 0x3Fu);
	case 4:
		return ((unsigned long)(p[0] & 0x07u) << 18) |
		       ((p[1] & 0x3Fu) << 12) | ((p[2] & 0x3Fu) << 6) |
		       (p[3] & 0x3Fu);
	default:
		return p[0];
	}
}

/* Pictographs and their variation selectors and joiners: the console's
 * fonts draw none of them, and a box reads worse than nothing. */
static inline bool update_drops_cp(unsigned long cp)
{
	return (cp >= 0x2600 && cp <= 0x27BF) ||   /* symbols, dingbats */
	       (cp >= 0x2B00 && cp <= 0x2BFF) ||   /* arrows, stars */
	       (cp >= 0xFE00 && cp <= 0xFE0F) ||   /* variation selectors */
	       cp == 0x200D ||                     /* zero width joiner */
	       cp >= 0x1F000;                      /* emoji */
}

typedef struct {
	char *out;
	size_t cap, len;
	bool full;   /* something did not fit */
} update_sink;

static inline void update_put(update_sink *s, const char *p, size_t n)
{
	if (s->len + n >= s->cap) {
		s->full = true;
		return;
	}
	memcpy(s->out + s->len, p, n);
	s->len += n;
	s->out[s->len] = '\0';
}

/* One line of Markdown's inline text, plain: "**a**", "__a__" and "`a`"
 * lose their marks, "[text](url)" keeps the text, "<br>" and emoji go. */
static inline void update_inline(update_sink *s, const char *p, size_t n)
{
	size_t i = 0;
	while (i < n) {
		char c = p[i];
		if ((c == '*' || c == '`') ||
		    (c == '_' && i + 1 < n && p[i + 1] == '_')) {
			i++;
			continue;
		}
		if (c == '[') {
			/* A link: its text, then past its "(url)". */
			const char *close = memchr(p + i, ']', n - i);
			if (close && (size_t)(close - p) + 1 < n &&
			    close[1] == '(') {
				const char *end = memchr(close, ')', n - (size_t)(close - p));
				if (end) {
					update_inline(s, p + i + 1, (size_t)(close - p) - i - 1);
					i = (size_t)(end - p) + 1;
					continue;
				}
			}
		}
		if (c == '<' && n - i >= 4 && strncmp(p + i, "<br", 3) == 0) {
			const char *end = memchr(p + i, '>', n - i);
			if (end) {
				i = (size_t)(end - p) + 1;
				continue;
			}
		}
		size_t len = update_utf8_len((unsigned char)c);
		if (i + len > n)
			len = n - i;
		if (len > 1 &&
		    update_drops_cp(update_utf8_cp((const unsigned char *)p + i, len))) {
			i += len;
			continue;
		}
		update_put(s, p + i, len);
		i += len;
	}
}

/* GitHub's Markdown `md` as plain lines in `out` (`cap` bytes, always
 * NUL-terminated): headings lose their "#", list items start with a
 * bullet, inline marks go (update_inline), "\r" goes, and runs of blank
 * lines become one, never at the start or the end. What does not fit is
 * cut at a line. Returns the length written. */
static inline size_t update_notes_plain(const char *md, char *out, size_t cap)
{
	if (!out || cap == 0)
		return 0;
	out[0] = '\0';
	if (!md)
		return 0;
	update_sink s = { out, cap, 0, false };
	bool blank = true;   /* the last line put was blank (or none yet) */
	const char *p = md;
	while (*p) {
		const char *nl = strchr(p, '\n');
		size_t n = nl ? (size_t)(nl - p) : strlen(p);
		const char *next = nl ? nl + 1 : p + n;
		while (n && (p[n - 1] == '\r' || p[n - 1] == ' '))
			n--;
		size_t lead = 0;
		while (lead < n && p[lead] == ' ')
			lead++;
		const char *line = p + lead;
		size_t len = n - lead;
		bool bullet = false;
		if (len && line[0] == '#') {
			while (len && line[0] == '#') {
				line++;
				len--;
			}
		} else if (len >= 2 && (line[0] == '-' || line[0] == '*' ||
		                        line[0] == '+') && line[1] == ' ') {
			bullet = true;
			line += 2;
			len -= 2;
		}
		while (len && line[0] == ' ') {
			line++;
			len--;
		}
		/* A rule ("---") is no text. */
		bool rule = len >= 3 && strspn(line, "-*_") >= len;
		if (len == 0 || rule) {
			blank = true;
		} else {
			size_t before = s.len;
			if (s.len > 0)
				update_put(&s, blank ? "\n\n" : "\n", blank ? 2 : 1);
			if (bullet)
				update_put(&s, "\xe2\x80\xa2 ", 4);   /* U+2022 */
			size_t at = s.len;
			update_inline(&s, line, len);
			/* What a dropped emoji left at the start ("⚠️ Known"). */
			size_t sp = 0;
			while (at + sp < s.len && out[at + sp] == ' ')
				sp++;
			if (sp) {
				memmove(out + at, out + at + sp, s.len - at - sp + 1);
				s.len -= sp;
			}
			/* A line that did not fit whole is taken back, and the
			 * text ends at the last whole one; one that held only
			 * emoji, the same, and the text goes on. */
			if (s.full || s.len == at) {
				s.len = before;
				out[s.len] = '\0';
				if (s.full)
					break;
			} else {
				blank = false;
			}
		}
		p = next;
	}
	return s.len;
}

#endif
