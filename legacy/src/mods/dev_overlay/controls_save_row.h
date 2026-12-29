/* controls_save_row.h: the two buttons of the Controls group that save the player's controls to
 * my_controls.ini in the game folder and load them back, and the line under them.
 *
 * Saving writes the file whole. Loading puts the bindings into obi.ini and this patch's control
 * settings into engine_fixes.ini, then has the game read its bindings again, so the loaded controls
 * are in force at once where the game's routines were found and on the next start where they were
 * not. The settings of this patch follow within about a second, as for every row of the group.
 */
#ifndef DEV_OVERLAY_CONTROLS_SAVE_ROW_H
#define DEV_OVERLAY_CONTROLS_SAVE_ROW_H

#include <stdbool.h>
#include <stddef.h>

/* False when the file could not be written. */
bool controls_save_row_save(void);

/* False when there was no file, it was not one this wrote, or a file could not be written. */
bool controls_save_row_load(void);

/* The line under the buttons: where the file is before any press, then what the last press came
 * to. `warn` is set when that was a failure. */
void controls_save_row_note(char *out, size_t size, bool *warn);

#endif /* DEV_OVERLAY_CONTROLS_SAVE_ROW_H */
