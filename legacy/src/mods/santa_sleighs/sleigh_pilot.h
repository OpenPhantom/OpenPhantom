/* sleigh_pilot.h: what the player asks of the sleigh, from the keyboard and the controller.
 *
 * The key RideKey or the button RideButton gets in and out. In it, the left stick or the keys the
 * player walks with steer. The right trigger or the run key goes, and the left trigger or the jump
 * key stops.
 */
#ifndef SANTA_SLEIGHS_SLEIGH_PILOT_H
#define SANTA_SLEIGHS_SLEIGH_PILOT_H

#include "ride_sites.h"
#include "sleigh_flight.h"

#include <stdbool.h>

/* Reads the settings again. */
void sleigh_pilot_settings(void);

/* Once a step. True when the player has just pressed to get in or out. */
bool sleigh_pilot_pressed(void);

/* A run or jump held while getting in counts only after it was let go. */
void sleigh_pilot_gets_in(void);

/* After sleigh_pilot_pressed in the same step. */
flight_wish_t sleigh_pilot_wish(const ride_sites_t *sites);

#endif /* SANTA_SLEIGHS_SLEIGH_PILOT_H */
