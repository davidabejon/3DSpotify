/* What spotify.cfg can hold, decided without console headers so the native
 * tests can check it. */
#ifndef CFG_LOGIC_H
#define CFG_LOGIC_H

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* The file is one "key=value" per line, and the first line with a key wins.
 * A value with a line break in it would write a line of its own: a display
 * name or a picture URL from the services (json_str turns "\n" into one)
 * could then set any key, a refresh_token ahead of the real one included.
 * So a key is non-empty, with no '=' and no '#' to start it, and neither
 * carries CR or LF. A NULL value is a removal, which is always fine. */
static inline bool cfg_entry_ok(const char *key, const char *value)
{
	if (!key || !key[0] || key[0] == '#' || strpbrk(key, "=\r\n"))
		return false;
	return !value || !strpbrk(value, "\r\n");
}

/* The last line of every file written whole: without it, a .new file may be
 * a write cut short. */
#define CFG_END_LINE "# end"

static inline bool cfg_file_complete(const char *path)
{
	FILE *f = fopen(path, "r");
	if (!f)
		return false;
	char line[1024];
	bool complete = false;
	while (fgets(line, sizeof(line), f))
		complete = strcmp(line, CFG_END_LINE "\n") == 0;
	fclose(f);
	return complete;
}

/* A write that stopped between writing `tmp` and putting it in the place of
 * `path` (power off): a whole `tmp` is the newest config, and holds the only
 * refresh token still good. A partial one is left for the next write. */
static inline void cfg_recover(const char *path, const char *tmp)
{
	if (!cfg_file_complete(tmp))
		return;
	remove(path);
	rename(tmp, path);
}

#endif
