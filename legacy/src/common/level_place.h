/* level_place.h: which level is being played, and where the player the camera follows stands.
 *
 * Both are read out of engine cells found by pattern at install: the campaign index and level
 * table for the level, the current view state for the player.
 */
#ifndef COMMON_LEVEL_PLACE_H
#define COMMON_LEVEL_PLACE_H

#include <stdbool.h>
#include <stddef.h>

/* Finds both, once per DLL, saying in the log which did not resolve. False when the level's name
 * cannot be read. */
bool level_place_resolve(void);

/* The playing level's row of the level table, 0 to 10, and its file stem, "fedship" out of
 * "level\fedship.b3d", in lower case. False when either does not read. */
bool level_place_name(int *index, char *stem, size_t size);

/* The view's anchor, the point the camera follows: the player in play. False when the view
 * state did not resolve or does not read. */
bool level_place_anchor(float out[3]);

#endif /* COMMON_LEVEL_PLACE_H */
