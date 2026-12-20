/* snow_roof.h: the geometry of "is there a roof above this point", with no engine in it.
 *
 * A roof is any world face that is not close to vertical, kept as its plane and its corners seen
 * from above. The world is a grid of one unit cells, and every face is listed in each cell it
 * covers, so the roofs over a point are among those of the point's own cell. The index here is
 * that grid in compressed rows: for each cell a run of roof numbers, and the highest point of any
 * roof in it for a quick refusal. snow_cover.c fills it from the engine; the unit test fills it
 * by hand.
 */
#ifndef SNOW_MODE_SNOW_ROOF_H
#define SNOW_MODE_SNOW_ROOF_H

#include <stdbool.h>
#include <stdint.h>

/* How far above a point a roof still shelters it, chosen from a survey of the eleven retail
 * levels' geometry. A face higher than this is taken for sky or a far ceiling, not a roof. */
#define SNOW_ROOF_REACH     8.0f

/* How far above a floor a face has to be before it is a roof over that floor and not the floor
 * itself, a step or a kerb. */
#define SNOW_ROOF_CLEARANCE 0.3f

/* A face steeper than this, by the z of its unit normal, is a wall and roofs nothing. */
#define SNOW_ROOF_LEAST_SLOPE 0.1f

typedef struct snow_roof {
    float   normal[3];   /* unit */
    float   offset;      /* the plane is normal . p + offset = 0 */
    float   x[4];
    float   y[4];
    float   top;         /* the highest corner's z */
    uint8_t corners;     /* 3 or 4 */
} snow_roof_t;

/* A roof from a face's corners and normal. False for fewer than three corners or more than
 * four, a normal steeper than SNOW_ROOF_LEAST_SLOPE or of no length, or any number that is not
 * finite. */
bool snow_roof_make(const float corner[][3], uint32_t corners, const float normal[3],
                    snow_roof_t *out);

/* Whether (x, y) lies inside the roof seen from above, by the crossing rule. */
bool snow_roof_contains(const snow_roof_t *roof, float x, float y);

/* The z of the roof's plane at (x, y). */
float snow_roof_height(const snow_roof_t *roof, float x, float y);

/* The cell grid. `cell_start` has width * height + 1 entries: cell c's roofs are
 * cell_roofs[cell_start[c]] up to cell_roofs[cell_start[c + 1]]. `cell_top` is the highest roof
 * point of each cell, below every z when the cell has none. */
typedef struct snow_roof_index {
    uint32_t           width;
    uint32_t           height;
    const uint32_t    *cell_start;
    const uint32_t    *cell_roofs;
    const float       *cell_top;
    const snow_roof_t *roofs;
} snow_roof_index_t;

/* The cell of (x, y): the engine's own reading, the coordinates truncated toward zero, x the
 * fast axis. False outside the grid: open sky. */
bool snow_roof_cell(const snow_roof_index_t *index, float x, float y, uint32_t *cell);

/* Whether a roof of the point's cell lies above (x, y, z) by at least `least` and at most
 * `most`. False outside the grid and for a point that is not finite. */
bool snow_roof_above(const snow_roof_index_t *index, float x, float y, float z, float least,
                     float most);

/* The same over a plain list of roofs, for the one cell the fallback reads each frame. */
bool snow_roof_above_any(const snow_roof_t *roofs, uint32_t count, float x, float y, float z,
                         float least, float most);

/* A set of engine addresses with a number for each, open addressing over a power of two table.
 * 0 is no address and cannot be stored. The storage is the caller's: `keys` and `values` of
 * `capacity` entries, a power of two at least twice what will be stored, keys zeroed. */
typedef struct snow_ptr_map {
    uint32_t *keys;
    uint32_t *values;
    uint32_t  mask;
    uint32_t  count;
} snow_ptr_map_t;

/* False when `capacity` is not a power of two of at least 2, or a pointer is missing. */
bool snow_ptr_map_init(snow_ptr_map_t *map, uint32_t *keys, uint32_t *values,
                       uint32_t capacity);

/* Stores or replaces. False for the key 0, or a table more than half full. */
bool snow_ptr_map_put(snow_ptr_map_t *map, uint32_t key, uint32_t value);

/* Whether `key` is stored, and its number when `value` is not NULL. */
bool snow_ptr_map_get(const snow_ptr_map_t *map, uint32_t key, uint32_t *value);

/* The power of two a map of `count` entries needs, at least twice `count`; 0 when that would
 * not fit in 32 bits. */
uint32_t snow_ptr_map_capacity(uint32_t count);

#endif /* SNOW_MODE_SNOW_ROOF_H */
