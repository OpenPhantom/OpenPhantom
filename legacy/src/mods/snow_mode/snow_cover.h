/* snow_cover.h: where it snows. Not in three levels, and not under a roof in the others.
 *
 * The Trade Federation ship, Otoh Gunga, the underwater city, and the final level get no snow at
 * all. Everywhere
 * else a floor with a roof over it stays bare and a flake under a roof is not drawn. There is no
 * indoor marker in the level data, so a roof is geometry: any face that is not a wall, over the
 * point and within SNOW_ROOF_REACH of it. The roofs are indexed once per level, on the first
 * frames the level is drawn with snow on, a few milliseconds a frame until done; until then, and
 * in the three levels, no snow is drawn. This is how snow behaves and has no switch of its own.
 */
#ifndef SNOW_MODE_SNOW_COVER_H
#define SNOW_MODE_SNOW_COVER_H

#include <stdbool.h>
#include <stdint.h>

/* Finds the campaign index and the level table, so a level can be told by its own name. False,
 * said in the log, when they do not resolve; the levels are then told by their grids. */
bool snow_cover_resolve(void);

/* Once per level frame while snow is wanted, with the world being drawn and the eye. A new level
 * is decided and its index begun here, and the build is carried on. */
void snow_cover_frame(uint32_t world, const float eye[3]);

/* No snow now: the level is one of the three, or its index is still being built. */
bool snow_cover_holds(void);

/* It snows in the level being drawn: it was judged, it is not one of the three, and its roofs are
 * indexed. Not the opposite of snow_cover_holds, which also says no before any level is judged. */
bool snow_cover_stands(void);

/* Whether the player was under a roof in the last frame of the level. */
bool snow_cover_player_sheltered(void);

/* Whether a roof shelters this floor face, by its engine address. */
bool snow_cover_floor_covered(const void *face);

/* Whether a roof lies over a flake at (x, y, z) within the reach. */
bool snow_cover_flake_sheltered(float x, float y, float z);

/* What the flakes are drawn at, 0 to 1: 1 while the index stands, and when it could not be built,
 * a fade to 0 over half a second while a roof is over the eye. */
float snow_cover_flake_fade(void);

#endif /* SNOW_MODE_SNOW_COVER_H */
