/* snow_cover_build.h: the roof index of one level, read out of the engine's world grid.
 *
 * Internal to snow_cover.c. The build reads the grid's cells once, in as many frames as it takes
 * at a few milliseconds each, copies what it needs into its own arrays, and from then on nothing
 * reads engine memory for it. snow_roof.c does the geometry.
 */
#ifndef SNOW_MODE_SNOW_COVER_BUILD_H
#define SNOW_MODE_SNOW_COVER_BUILD_H

#include "snow_roof.h"

#include <stdbool.h>
#include <stdint.h>

/* What tells one level from the next: the world record, its grid and vertex table, the grid's
 * size, and how many level starts snow_settle.c has heard. */
typedef struct snow_world_key {
    uint32_t world;
    uint32_t grid;
    uint32_t vertices;
    uint32_t width;
    uint32_t height;
    uint32_t levels;
} snow_world_key_t;

/* Reads the key's engine half out of the world record at `world`. False when it does not read or
 * the grid is not one a level could have. */
bool snow_cover_read_key(uint32_t world, snow_world_key_t *key);

typedef enum snow_build_result {
    SNOW_BUILD_WORKING = 0,
    SNOW_BUILD_DONE,
    SNOW_BUILD_FAILED
} snow_build_result_t;

typedef struct snow_build_stats {
    uint32_t slots;        /* every slot of every cell */
    uint32_t faces;        /* faces read, the cells' own and those only referenced */
    uint32_t roofs;
    uint32_t floors;       /* faces that face upwards */
    uint32_t covered;      /* ... of which a roof shelters or a painted cell holds */
    uint32_t painted;      /* ... of those, the ones only a painted cell holds */
    uint32_t frames;
    double   milliseconds;
} snow_build_stats_t;

/* Drops the last index and begins one for `key`. `indoor` is the level's painted cells, one bit
 * a cell over the grid, or NULL; a floor whose middle is painted counts as covered. It is the
 * caller's and has to stand until the next start. */
void snow_cover_build_start(const snow_world_key_t *key, const uint8_t *indoor);

/* Works until `budget_ms` has passed or the build is done. */
snow_build_result_t snow_cover_build_step(double budget_ms);

void snow_cover_build_free(void);

const snow_roof_index_t  *snow_cover_build_index(void);
const snow_build_stats_t *snow_cover_build_stats(void);

/* Whether a roof shelters the floor face at this engine address. */
bool snow_cover_build_covered(uint32_t face);

/* The fallback when the build failed: whether a roof lies over `point` within the reach, read
 * from the engine for the one cell the point is in. */
bool snow_cover_column_roofed(const snow_world_key_t *key, const float point[3]);

#endif /* SNOW_MODE_SNOW_COVER_BUILD_H */
