/* sleigh_park.h: where a sleigh stands, and the arithmetic of parking it, with no engine in it.
 *
 * A place is a point on the floor and the way the sleigh points. Forwards is +y, up is +z and a
 * turn goes anticlockwise seen from above, as the engine's own.
 */
#ifndef SANTA_SLEIGHS_SLEIGH_PARK_H
#define SANTA_SLEIGHS_SLEIGH_PARK_H

#include <stdbool.h>
#include <stdint.h>

typedef struct sleigh_place {
    float at[3];
    float turn;                 /* radians */
} sleigh_place_t;

/* The spots tried for a new sleigh, best first: ahead of the player, to either side, behind. */
#define SLEIGH_SPOTS      8u
#define SLEIGH_SPOT_AWAY  2.2f

/* A floor this much higher or lower than the player's is another floor. */
#define SLEIGH_SAME_FLOOR 0.6f

/* The player can get in from this far. */
#define SLEIGH_REACH      2.6f
#define SLEIGH_REACH_UP   1.2f

/* The height of the floor at a point, asked of the engine. False with no floor there. */
typedef bool (*sleigh_floor_fn_t)(const float at[3], float *height);

/* A spot near `player` with the player's own floor under it and half way to it. With none free it
 * is where the player stands. */
sleigh_place_t sleigh_park_spot(const sleigh_place_t *player, sleigh_floor_fn_t floor);

bool sleigh_park_in_reach(const sleigh_place_t *sleigh, const float player[3]);

/* Part of the way from one place to another, `share` from 0 to 1, turning the short way round. */
sleigh_place_t sleigh_park_between(const sleigh_place_t *from, const sleigh_place_t *to,
                                   float share);

/* A place out of a matrix of three rows and a point, upright, and back. */
sleigh_place_t sleigh_park_of(const float matrix[12]);
void           sleigh_park_matrix(const sleigh_place_t *place, float matrix[12]);

#endif /* SANTA_SLEIGHS_SLEIGH_PARK_H */
