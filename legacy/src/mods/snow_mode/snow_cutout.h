/* snow_cutout.h: which floor pictures have holes in them.
 *
 * Every texel of a level's texture pages that holds colour 0 is see-through: the engine builds each
 * page with that colour as its key (0x0040EC33). Leaves, railings and grilles are drawn that way,
 * and so are the invisible floors that only stop a body. Snow laid over such a face would fill its
 * holes, so a face whose patch of the page has more than a few of these texels gets none.
 *
 * The share is counted once per material, the first time one of its faces is drawn.
 */
#ifndef SNOW_MODE_SNOW_CUTOUT_H
#define SNOW_MODE_SNOW_CUTOUT_H

#include <stdbool.h>
#include <stdint.h>

/* A patch with a larger share than this is a cutout. Solid floors reach 0.05 where their patch
 * takes in the edge of its neighbour; the thinnest leaves begin at 0.09. */
#define SNOW_CUTOUT_SHARE 0.06f

/* The rectangle of a page, in texels, that four corners (u, v) take in: x0, y0, x1, y1, the last
 * two one past it. Never empty. False when a corner is no number or lies outside the page. */
bool snow_cutout_patch(const float uv[8], uint32_t width, uint32_t height, uint32_t patch[4]);

/* How many of `count` texels are see-through. */
uint32_t snow_cutout_clear(const uint8_t *texels, uint32_t count);

/* Once per frame before the first face: `level` is the count of level starts. Another world or
 * level forgets what was counted. */
void snow_cutout_begin(uintptr_t world, uint32_t level);

/* Whether the face with this material is a cutout. A material or page that does not read is taken
 * for solid. */
bool snow_cutout_is(int32_t material);

#endif /* SNOW_MODE_SNOW_CUTOUT_H */
