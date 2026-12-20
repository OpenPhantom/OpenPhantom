/* snow_indoor_table.h: interiors marked by hand, where the level has no ceiling to tell them by.
 *
 * Each entry is one run of painted cells in one row of a level's world grid: { level, y, x0, x1 },
 * the cells (x0, y) to (x1, y) inclusive. A cell is the engine's own, a world position's x and y
 * truncated toward zero. The level is the row of the campaign's level table, 0 to 10, by the
 * names below or by number.
 */
#ifndef SNOW_MODE_SNOW_INDOOR_TABLE_H
#define SNOW_MODE_SNOW_INDOOR_TABLE_H

#include <stdint.h>

typedef struct snow_indoor_run {
    uint16_t level;
    uint16_t y;
    uint16_t x0;
    uint16_t x1;
} snow_indoor_run_t;

/* The campaign's level table, in its own order (0x004AE388). */
#define SNOW_LEVEL_FEDSHIP  0u
#define SNOW_LEVEL_SWAMP    1u
#define SNOW_LEVEL_GUNGA    2u
#define SNOW_LEVEL_GARDEN   3u
#define SNOW_LEVEL_QUEEN    4u
#define SNOW_LEVEL_ESPA     5u
#define SNOW_LEVEL_RACE     6u
#define SNOW_LEVEL_MAUL     7u
#define SNOW_LEVEL_BIGCITY  8u
#define SNOW_LEVEL_ASSAULT  9u
#define SNOW_LEVEL_FINAL    10u
#define SNOW_LEVEL_COUNT    11u

/* A level no run belongs to, which ends the table and is skipped wherever it stands. */
#define SNOW_INDOOR_END     0xFFFFu

/* The table and how many entries it holds, the end marker included. */
const snow_indoor_run_t *snow_indoor_table(uint32_t *count);

#endif /* SNOW_MODE_SNOW_INDOOR_TABLE_H */
