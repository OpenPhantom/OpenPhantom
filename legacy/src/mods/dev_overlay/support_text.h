/* support_text.h: what of a player's files goes into the support file, one line at a time.
 *
 * The file is made to be posted where strangers read it, so three things are blanked out: the user
 * name inside a path, an internet address, and the multiplayer settings that name the player or
 * say where they connect.
 */
#ifndef DEV_OVERLAY_SUPPORT_TEXT_H
#define DEV_OVERLAY_SUPPORT_TEXT_H

#include <stdbool.h>
#include <stddef.h>

/* The section a line of an ini file stands in, carried from line to line. */
#define SUPPORT_SECTION_MAX 64u
typedef struct support_ini {
    char section[SUPPORT_SECTION_MAX];
} support_ini_t;

/* Blanks the user name after "Users" or "home" in a path, and every a.b.c.d address except
 * 127.0.0.1 and 0.0.0.0, in place. The line never grows. */
void support_text_redact(char *line);

/* Whether a line of an ini file is worth sending: a heading or a setting, not a comment or a blank
 * line. A private setting keeps its name and loses its value, in place. */
bool support_text_ini_line(support_ini_t *ini, char *line);

#endif /* DEV_OVERLAY_SUPPORT_TEXT_H */
