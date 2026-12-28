#include "update3ds.h"

#include "http3ds.h"
#include "json3ds.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The answer carries the release's notes and every asset's details: a few
 * KB for this project, well under this. */
#define UPDATE_REPLY_MAX (256 * 1024)

/* GitHub refuses requests without a User-Agent; this one says which app
 * asks, and nothing about who. The API version pins the answer's shape. */
#define UPDATE_HEADERS \
	"User-Agent: 3DSpotify/" APP_VERSION_STR " (Nintendo 3DS)\r\n" \
	"X-GitHub-Api-Version: 2022-11-28\r\n"

/* The release's notes, a Markdown string of any length, made plain into
 * `out`. Empty when absent or null. */
static void read_notes(const char *json, size_t len, update_status *out)
{
	out->notes[0] = '\0';
	const char *v;
	size_t vlen;
	if (!json_member(json, len, "body", &v, &vlen) || vlen < 2 || v[0] != '"')
		return;
	/* Decoded, a string is never longer than its escaped form. */
	char *md = malloc(vlen + 1);
	if (!md)
		return;
	if (json_slice_str(v, vlen, md, vlen + 1))
		update_notes_plain(md, out->notes, sizeof(out->notes));
	free(md);
}

update_fetch_result update_fetch_latest(update_status *out, char *err,
                                        size_t errlen)
{
	http_reply r;
	memset(&r, 0, sizeof(r));
	if (http_request_ex(UPDATE_HOST, UPDATE_PATH, "GET", NULL, NULL,
	                    "application/vnd.github+json", UPDATE_HEADERS, NULL, 0,
	                    UPDATE_REPLY_MAX, &r) != 0) {
		snprintf(err, errlen, "github: %s", r.err);
		http_reply_free(&r);
		return UPDATE_FETCH_ERR;
	}
	int status = r.status;
	if (status != 200) {
		snprintf(err, errlen, "github: HTTP %d", status);
		http_reply_free(&r);
		return status == 404 ? UPDATE_FETCH_NONE
		     : status == 403 || status == 429 ? UPDATE_FETCH_LIMITED
		     : UPDATE_FETCH_ERR;
	}
	/* Top-level members only: the author and every asset carry keys of
	 * their own ("name", "html_url"). */
	char tag[UPDATE_TAG_MAX];
	char date[32];
	if (!r.body ||
	    !json_member_str(r.body, r.len, "tag_name", tag, sizeof(tag)) ||
	    !tag[0]) {
		snprintf(err, errlen, "github: no tag_name");
		http_reply_free(&r);
		return UPDATE_FETCH_ERR;
	}
	snprintf(out->tag, sizeof(out->tag), "%s", tag);
	/* "2026-12-20T10:59:26Z": the day is enough. */
	out->date[0] = '\0';
	if (json_member_str(r.body, r.len, "published_at", date, sizeof(date)) &&
	    strlen(date) >= 10)
		snprintf(out->date, sizeof(out->date), "%.10s", date);
	read_notes(r.body, r.len, out);
	http_reply_free(&r);
	return UPDATE_FETCH_OK;
}
