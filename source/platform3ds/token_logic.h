#ifndef TOKEN_LOGIC_H
#define TOKEN_LOGIC_H

/* When the library token is renewed: no console headers, so the native
 * tests can exercise it on the host. */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

/* Renewed this long before it expires: room for a slow sign-in and for a
 * few failed tries while the old one still works. */
#define TOKEN_RENEW_MARGIN_S 300
/* Between two tries, whatever asked for them: a server that refuses every
 * token must not be asked without pause. */
#define TOKEN_RENEW_RETRY_MS 30000

/* `rejected`: a request carrying the token came back 401. */
static inline bool token_renew_due(time_t now, time_t expires_at,
                                   bool rejected, uint64_t now_ms,
                                   uint64_t retry_at_ms)
{
	if (now_ms < retry_at_ms)
		return false;
	return rejected || now >= expires_at - TOKEN_RENEW_MARGIN_S;
}

/* Which Bearer a request carried, in one word that a worker thread can
 * compare without reading the token another thread may be replacing
 * (FNV-1a). Never 0, which means none. */
static inline uint32_t token_tag(const char *token)
{
	if (!token || !token[0])
		return 0;
	uint32_t h = 2166136261u;
	for (const unsigned char *p = (const unsigned char *)token; *p; p++)
		h = (h ^ *p) * 16777619u;
	return h ? h : 1;
}

#endif
