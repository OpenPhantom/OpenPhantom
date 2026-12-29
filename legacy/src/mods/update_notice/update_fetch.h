/* update_fetch.h: reads the project's version file from GitHub.
 *
 * One GET over TLS, with no cookies, no name and nothing about the player or the machine in it.
 */
#ifndef UPDATE_FETCH_H
#define UPDATE_FETCH_H

#include <stdbool.h>
#include <stddef.h>

/* The whole file is three short lines. An answer that fills this is not that file. */
#define UPDATE_FETCH_MAX 2048u

/* Blocks until the answer is there or a timeout has run out, so it belongs on a thread of its own.
 * False when there is no network, when the answer is not a 200 and when it does not fit; `out_why`
 * then says which, for the log. */
bool update_fetch(const wchar_t *host, const wchar_t *path, char *out, size_t size,
                  size_t *out_size, const char **out_why);

#endif /* UPDATE_FETCH_H */
