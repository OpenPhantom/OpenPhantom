/* snowman_spots.h: where the snowmen stand, level by level, with no engine in it.
 *
 * The spots were picked once for each retail level out of its own floors and walls, and then read
 * over on a map: under the open sky, flat and dry, within a couple of units of a wall with his back
 * to it, clear of every route a character walks and of everything that moves, and nine units at
 * least from the next one on the same floor. Each names the floor corner beside it. A level whose
 * corner of that number lies somewhere else is not the level the spot was picked for, and has no
 * snowman there.
 */
#ifndef SNOWMEN_SNOWMAN_SPOTS_H
#define SNOWMEN_SNOWMAN_SPOTS_H

#include <stdbool.h>
#include <stdint.h>

typedef struct snowman_spot {
    float    at[3];
    uint16_t turn;               /* degrees, the way he faces, counted from +x towards +y */
    uint16_t corner;             /* the number of the floor corner beside him */
} snowman_spot_t;

/* The spots of the level of this name, "espa", and how many. NULL for a level without any: the
 * three that have no snow, and any that is not one of the game's own. */
const snowman_spot_t *snowman_spots_of(const char *level, uint32_t *count);

/* Whether `corner`, read from the level being played, is the one beside `spot`. */
bool snowman_spot_fits(const snowman_spot_t *spot, const float corner[3]);

#endif /* SNOWMEN_SNOWMAN_SPOTS_H */
