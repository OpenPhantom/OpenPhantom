/* rumble.h: the controller rumbles when the player is hurt and on a Force push,
 * [controller_input] Rumble.
 *
 * The game has no rumble of its own. This reads four values of the running game and writes none:
 * the player's health, the flash the health bar gets with every hit, the action the player is in
 * and how full the Force meter was when a push began. rumble_rule.h decides what is felt.
 */
#ifndef CONTROLLER_INPUT_RUMBLE_H
#define CONTROLLER_INPUT_RUMBLE_H

#include <stdbool.h>
#include <stdint.h>

/* Finds the values and reads the settings. A place that does not resolve is said in the log and
 * leaves the pad without rumble. Install time, before the poll thread starts. */
void rumble_install(void);

/* One poll of the pad thread, with a pad in `slot`. `allowed` is false while the game is not the
 * window in front, and the motors then stop. Reads the switch again about once a second. */
void rumble_poll(uint32_t slot, bool allowed);

/* The pad has gone. What its motors were last told is forgotten, so one that comes back is told
 * again. */
void rumble_pad_lost(void);

#endif /* CONTROLLER_INPUT_RUMBLE_H */
