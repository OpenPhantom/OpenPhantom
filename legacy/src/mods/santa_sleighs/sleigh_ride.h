/* sleigh_ride.h: the sleigh the player can fly, behind the key Ride.
 *
 * The switch parks one beside the player. A press of RideKey or RideButton next to it gets the
 * player in, and it flies (sleigh_air.h) until the next press brings it down and leaves it there.
 * For single player only: in a session one engine moves every player through the same steps.
 */
#ifndef SANTA_SLEIGHS_SLEIGH_RIDE_H
#define SANTA_SLEIGHS_SLEIGH_RIDE_H

#include <stdbool.h>

/* Places the detours. Needs world_draw_resolve and model_view_resolve. False, with the reason
 * logged, when one could not be placed. */
bool sleigh_ride_install(void);

#endif /* SANTA_SLEIGHS_SLEIGH_RIDE_H */
