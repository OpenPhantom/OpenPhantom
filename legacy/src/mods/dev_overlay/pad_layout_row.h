/* pad_layout_row.h: the PlayStation controller layout as one switch of the Controls group.
 *
 * ON gives the pad the buttons the PlayStation release has. OFF gives the player's own back, as
 * they stood when the switch was turned on, or the game's built in layout when there were none.
 * Both are written to the game's own obi.ini and read into the running game at once.
 *
 * The row reads ON while that layout is the one in the file. A button changed on the game's
 * controls screen afterwards makes the row read OFF, and turning it on again keeps the changed
 * bindings aside in their turn.
 */
#ifndef DEV_OVERLAY_PAD_LAYOUT_ROW_H
#define DEV_OVERLAY_PAD_LAYOUT_ROW_H

#include <stdbool.h>

bool pad_layout_row_get(void);

/* False when obi.ini could not be written. */
bool pad_layout_row_set(bool enabled);

/* True when a change made here waits for the next start: the game's routines were not found, or
 * the last change was written but could not be put in force while the game runs. */
bool pad_layout_row_waits_for_restart(void);

#endif /* DEV_OVERLAY_PAD_LAYOUT_ROW_H */
