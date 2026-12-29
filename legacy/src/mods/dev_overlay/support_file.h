/* support_file.h: one file with everything a report needs, made from the panel.
 *
 * A report without the log cannot be looked into, and asking for it, then for the settings, then
 * for the log before that, takes a player days. This puts them into one text file in the game
 * folder: what the machine and the patch are, the files in the game folder and in mods, the
 * settings without their comments, and the logs of this run and the last. Nothing is sent anywhere.
 */
#ifndef DEV_OVERLAY_SUPPORT_FILE_H
#define DEV_OVERLAY_SUPPORT_FILE_H

#include <stdbool.h>
#include <stddef.h>

#define SUPPORT_FILE_NAME "openphantom_support.txt"

/* Writes the file, over one that is there. False, said in the log, when it could not be written;
 * the file that was there is then left as it was. */
bool support_file_make(void);

/* The line under the button: what the file is before a press, then what the last press came to.
 * `warn` is set when that was a failure. */
void support_file_note(char *out, size_t size, bool *warn);

#endif /* DEV_OVERLAY_SUPPORT_FILE_H */
