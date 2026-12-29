/* profile_section.h: one section of an ini file held in memory, read through the profile API.
 *
 * The controller layout and the saved controls both judge a whole section of obi.ini at once:
 * which bindings it carries, which of them to keep, which to remove. The profile API hands a
 * section over as one block, and these are the few things both need to do with it.
 */
#ifndef DEV_OVERLAY_PROFILE_SECTION_H
#define DEV_OVERLAY_PROFILE_SECTION_H

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

/* The [options] section of a played installation is under four kilobytes. */
#define PROFILE_SECTION_MAX  16384u
#define PROFILE_NAME_MAX_LEN 32u

/* `key=value` runs, each ended by a NUL, with a second NUL after the last. */
typedef struct profile_section {
    char text[PROFILE_SECTION_MAX];
} profile_section_t;

/* Reads `section` of the file at `path`. A section or a file that is not there reads as empty. */
void profile_section_load(const char *path, const char *section, profile_section_t *out);

/* Splits one run into its name and value. False for a line that has no name or one too long to be
 * a key of the game's. */
bool profile_entry_split(const char *entry, char name[PROFILE_NAME_MAX_LEN], const char **value);

/* The value of `wanted`, its case ignored, or NULL when the section does not carry it. */
const char *profile_section_value(const profile_section_t *section, const char *wanted);

/* Walks the runs: `entry` starts at section->text and moves on until it points at the final NUL. */
#define PROFILE_FOR_EACH(entry, section)                                                          \
    for ((entry) = (section)->text; *(entry) != '\0'; (entry) += strlen(entry) + 1u)

#endif /* DEV_OVERLAY_PROFILE_SECTION_H */
