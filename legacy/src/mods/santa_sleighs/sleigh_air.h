/* sleigh_air.h: the player as the pilot, one engine step at a time.
 *
 * The engine walks the player through thirteen steps, and each of its modes may put a routine of
 * its own in the place of any of them. Flying is such a mode, with this DLL's routines for the
 * steering, the pose, the move and the walls. The rest is the engine's: damage, the weapon, the
 * bodies in the way and the camera. The mode stands in the player's record only while the engine
 * walks the steps.
 */
#ifndef SANTA_SLEIGHS_SLEIGH_AIR_H
#define SANTA_SLEIGHS_SLEIGH_AIR_H

#include "ride_sites.h"

#include <stdbool.h>
#include <stdint.h>

typedef enum air_end {
    AIR_FLIES = 0,
    AIR_LANDED,             /* the player stands on the floor again */
    AIR_LOST                /* something else took the player: a death, a script, a loaded game */
} air_end_t;

/* Places the detour on the engine's save, so a game saved in the air has the player on the floor
 * below. False, with the reason logged, when it could not. */
bool sleigh_air_install(const ride_sites_t *sites);

/* The player stands and has got in. */
void sleigh_air_start(uint32_t player);

/* One step, with the engine's own walk through the steps. `going_speed` is in units a second. */
air_end_t sleigh_air_step(uint32_t player, player_step_fn_t engines, float going_speed);

/* Comes down to let the player out, or flies on when it was coming down. False with no floor
 * below. */
bool sleigh_air_land(void);

/* The player is out of it at once, and stands on the last floor below it. */
void sleigh_air_stop(void);

/* Where its nose points and how it leans now, in degrees, and whether it is in use. */
bool sleigh_air_pose(float *nose, float *lean);

#endif /* SANTA_SLEIGHS_SLEIGH_AIR_H */
