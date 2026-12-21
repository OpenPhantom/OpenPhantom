/* controls_file.h: a player's controls saved to a file of their own, and read back from it.
 *
 * A player asked to keep their bindings somewhere safe and bring them back later. Everything that
 * decides how the game is played goes into one file in the game folder, my_controls.ini: the
 * keyboard and pad bindings from the game's obi.ini, and this patch's control settings from
 * engine_fixes.ini, the same list the installer carries over an update. The player can copy the
 * file anywhere and put it back to load it.
 *
 * Loading replaces the bindings in obi.ini with the saved ones, removing any the file does not
 * have, so the game fills those from its built in layout exactly as it did when the file was saved.
 * A setting of this patch that the file does not carry is left as it is.
 *
 * Every call takes the paths, so a test can work on files of its own.
 */
#ifndef DEV_OVERLAY_CONTROLS_FILE_H
#define DEV_OVERLAY_CONTROLS_FILE_H

#include <stdbool.h>

/* The file's name in the game folder. */
#define CONTROLS_FILE_NAME "my_controls.ini"

typedef enum controls_file_result {
    CONTROLS_FILE_OK = 0,
    CONTROLS_FILE_MISSING,        /* there is no saved file to load */
    CONTROLS_FILE_NOT_CONTROLS,   /* a file of that name this did not write */
    CONTROLS_FILE_WRITE_FAILED    /* a file could not be written; see the log */
} controls_file_result_t;

typedef struct controls_paths {
    const char *game;    /* obi.ini */
    const char *patch;   /* engine_fixes.ini */
    const char *saved;   /* my_controls.ini */
} controls_paths_t;

/* Writes the saved file whole, replacing one that is there. A save that fails half way leaves the
 * old file as it was. */
controls_file_result_t controls_file_save(const controls_paths_t *paths);

/* Puts the saved controls into obi.ini and engine_fixes.ini. `wine` leaves D-pad up unbound when
 * the file binds it to walking, as the installer does, because Wine reports the D-pad as pushed up
 * all the time. */
controls_file_result_t controls_file_load(const controls_paths_t *paths, bool wine);

#endif /* DEV_OVERLAY_CONTROLS_FILE_H */
