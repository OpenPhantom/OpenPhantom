/* sky_data.h: the sky block a level carries, read into six pictures.
 *
 * The block is the first thing the editor writes into a level's trailer, and its own shape is
 * deliberately dull: a version, a face count, and then each face as a size and its pixels. It
 * carries no file format, because a decoder is a dependency and the editor is already holding
 * the pixels when it writes the level.
 *
 *   u16  version        1
 *   u16  faces          how many face records follow, in the order below
 *   per face:
 *     u16 width
 *     u16 height
 *     u8  format        0: three bytes a pixel, blue green red, rows from the top
 *     u8  reserved[3]
 *     then width * height * 3 bytes
 *
 * A face whose width or height is zero is one the author did not paint, and it is left out of the
 * sky; nothing is invented for it. The faces are in the order north, east, south, west, up and
 * down, the same order the pass itself keeps them in.
 *
 * A version this build does not know is refused whole, and said so once, which is the one case
 * where refusing beats guessing: a sky drawn from a layout that has moved is worse than no sky.
 *
 * Internal to editor_b3d_compatibility.
 */
#ifndef EDITOR_B3D_COMPATIBILITY_SKY_DATA_H
#define EDITOR_B3D_COMPATIBILITY_SKY_DATA_H

#include "sky_cube.h"

#include <stdbool.h>
#include <stdint.h>

#define SKY_DATA_TAG     "OPX_SKY "
#define SKY_DATA_VERSION 1u
#define SKY_DATA_FORMAT_BGR24 0u

/* One face's pixels, in the order the pass wants them. */
typedef struct sky_image {
    uint32_t *pixels;    /* width * height, packed ARGB, freed with sky_data_free */
    uint32_t  width;
    uint32_t  height;
} sky_image_t;

typedef struct sky_data {
    sky_image_t face[SKY_FACE_COUNT];
} sky_data_t;

/* Reads a sky block into `out`. False when the block is not this build's version, is cut short,
 * or holds no face with any pixels in it. */
bool sky_data_read(const uint8_t *bytes, uint32_t size, sky_data_t *out);

void sky_data_free(sky_data_t *data);

#endif /* EDITOR_B3D_COMPATIBILITY_SKY_DATA_H */
