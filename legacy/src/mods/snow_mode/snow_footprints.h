/* snow_footprints.h: the player leaves prints in the snow, [snow_mode] Footprints.
 *
 * The engine already prints the player's steps, the dark wet print a body leaves for eight
 * seconds after it walked through water. While the switch is on, snow is live and the floor
 * snow is thick enough (SNOW_PRINT_LEAST_GROUND), every step on a floor that is not water prints
 * that way, the prints last 14 seconds instead of 4, a polygon keeps up to three times as many,
 * and the print pool's forgotten slots are freed once a frame so the prints keep coming for the
 * whole level. Otherwise every number is as the game shipped it.
 */
#ifndef SNOW_MODE_SNOW_FOOTPRINTS_H
#define SNOW_MODE_SNOW_FOOTPRINTS_H

#include "common/patch.h"

#include <stdbool.h>

/* Finds the four locations and checks each holds what the game shipped. False, said in the log,
 * when any of them does not. */
bool snow_footprints_resolve(void);

/* Repoints the wet test's window operand to this module's own float, which holds the shipped 8.0
 * until the switch says otherwise. Written through `journal`, so the caller can take it back. */
bool snow_footprints_place(patch_journal_t *journal);

/* Whether the operand stands repointed. */
bool snow_footprints_installed(void);

/* Puts the print pass on while `wanted` (Footprints=1, and it snows in the level being drawn) and
 * the floor snow is thick enough (snow_print_ground_ready of `cover` and `settle`), off otherwise,
 * writing only what differs. On the game thread, once per frame with a world in it and after the
 * level has been judged: judged earlier, an indoor level got a print on its first step. */
void snow_footprints_apply(bool wanted, float cover, float settle);

/* Whether the player stands under a roof, where the floor has no snow. Under one only the game's
 * own wet prints are laid. */
void snow_footprints_shelter(bool sheltered);

/* A level has begun and nothing is known about it yet: off until snow_footprints_apply says
 * otherwise. The player takes steps before the first frame of a level is drawn. */
void snow_footprints_level_start(void);

/* Once a frame: while the prints are on, frees the pool slots the engine has forgotten. */
void snow_footprints_frame(void);

#endif /* SNOW_MODE_SNOW_FOOTPRINTS_H */
