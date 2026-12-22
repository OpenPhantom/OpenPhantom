/* overlay_play.h: the panel's group for how the game is played, under the heading Gameplay.
 *
 * Two switches, and the quick load with its key. A multiplayer session takes the quick load; the
 * rest is this player's own convenience. The switches are play_values.h's.
 */
#ifndef DEV_OVERLAY_OVERLAY_PLAY_H
#define DEV_OVERLAY_OVERLAY_PLAY_H

#include "overlay_model.h"

#include <stdbool.h>
#include <stdint.h>

typedef enum overlay_play_slot {
    OVERLAY_PLAY_QUICK_LOAD = 0,
    OVERLAY_PLAY_QUICK_KEY,
    OVERLAY_PLAY_QUICK_NOTE,
    OVERLAY_PLAY_PAUSE_AWAY,
    OVERLAY_PLAY_SKIP_LOGOS,
    OVERLAY_PLAY_ROW_COUNT
} overlay_play_slot_t;

/* Fills everything about one row except `group` and `id`, which belong to the caller's numbering.
 * `capturing` says the key row waits for a key. */
void overlay_play_row(uint32_t slot, bool capturing, overlay_row_t *out);

/* A press on a switch or the button. */
bool overlay_play_toggle(uint32_t slot);

/* Binds the quick load's key. False for any other row and for a key that is refused. */
bool overlay_play_bind(uint32_t slot, int32_t virtual_key);

#endif /* DEV_OVERLAY_OVERLAY_PLAY_H */
