/* pad_layout_live.h: the game told to read its pad bindings again while it runs.
 *
 * The game reads obi.ini's bindings once, as it starts. Everything needed to do it again is in the
 * game already: the routines that read the keyboard's table and the pad's from the file, and the
 * one that clears the bindings in force and installs the set the current screen uses. This file
 * finds the three and calls them, so bindings written to the file are in the player's hands at
 * once.
 */
#ifndef DEV_OVERLAY_PAD_LAYOUT_LIVE_H
#define DEV_OVERLAY_PAD_LAYOUT_LIVE_H

#include <stdbool.h>
#include <stdint.h>

/* Reads the keyboard and pad bindings in obi.ini into the running game, with the pad switched on
 * or off as `enabled` says. False when the routines were not found in this build or the game's
 * input has not started; the file then takes effect on the next start. */
bool pad_layout_live_apply(int32_t enabled);

/* Whether the routines were found in this build, so a change can take effect while the game
 * runs. Looks for them the first time it is asked and remembers the answer. */
bool pad_layout_live_available(void);

#endif /* DEV_OVERLAY_PAD_LAYOUT_LIVE_H */
