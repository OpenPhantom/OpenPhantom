/* snow_cover_read.h: the engine's world grid, read through guarded copies.
 *
 * Internal to the cover index. What a world record, a cell and a face hold, the one reader each,
 * and the one cell fallback the index uses when it cannot be built. The layout and the address
 * each field is proven at are in snow_cover_read.c.
 */
#ifndef SNOW_MODE_SNOW_COVER_READ_H
#define SNOW_MODE_SNOW_COVER_READ_H

#include "snow_cover_build.h"

#include <stdbool.h>
#include <stdint.h>

#define SNOW_SLOT_SIZE      0x40u
#define SNOW_VERTEX_STRIDE  0x20u

/* What the index keeps of a face. */
typedef struct snow_cover_face {
    uint32_t addr;
    uint16_t index[4];
    float    normal[3];
    uint16_t surface;
    uint8_t  corners;
    uint8_t  link;
    uint8_t  blend;
} snow_cover_face_t;

/* A face's record, 0x40 bytes, as the index keeps it. */
void snow_cover_take_face(const uint8_t *record, uint32_t addr, snow_cover_face_t *out);

/* Whether a face can be a roof: three or four corners, not on a mover, drawn, not water, not
 * see-through. */
bool snow_cover_roof_candidate(const snow_cover_face_t *face);

/* Whether a face is a floor that can carry snow and stays where it is. */
bool snow_cover_floor_candidate(const snow_cover_face_t *face);

/* Reads the cell at `at`, two guarded copies, and hands each face slot to `face` with its
 * engine address and each list entry's face address to `ref`. 0 is an empty cell. False when a
 * copy refused or a callback did; `slots` counts the cell's slots. */
bool snow_cover_read_cell(uint32_t at, bool (*face)(const uint8_t *, uint32_t),
                          bool (*ref)(uint32_t), uint32_t *slots);

#endif /* SNOW_MODE_SNOW_COVER_READ_H */
