/* original_hold_row.h: the key and the pad button a player holds for the game's own movement.
 *
 * Two keys of [enhanced_input], OriginalMovementKey and OriginalMovementButton, read again about
 * once a second by the DLL that owns them. They do something only while free look or strafe is on.
 */
#ifndef DEV_OVERLAY_ORIGINAL_HOLD_ROW_H
#define DEV_OVERLAY_ORIGINAL_HOLD_ROW_H

#include <stdbool.h>
#include <stdint.h>

/* The bound key as a Windows virtual key code, 0 for none. */
int32_t original_hold_row_key(void);

/* Binds it. Refuses, and says so, a key the panel or one of its modes already has. */
bool original_hold_row_bind(int32_t virtual_key);

/* Whether this key is the hold's now: bound to it, with free look or strafe on. */
bool original_hold_row_key_is(int32_t virtual_key);

/* The button as the row shows it: one of the names below, "none", or what the player typed into the
 * file, a chord for one. Points at a buffer of this file's own. */
const char *original_hold_row_button(void);

/* Writes the next button of the list, or none after the last. */
bool original_hold_row_next_button(void);

#endif /* DEV_OVERLAY_ORIGINAL_HOLD_ROW_H */
