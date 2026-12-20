/* snow_indoor.h: the painted interiors of one level as a bit a grid cell, with no engine in it.
 *
 * When a level's roof index is built, the runs of snow_indoor_table.c that belong to it are
 * turned into one bit per cell of its grid, so asking whether a point is painted is one bit
 * test however long the table grows.
 */
#ifndef SNOW_MODE_SNOW_INDOOR_H
#define SNOW_MODE_SNOW_INDOOR_H

#include "snow_indoor_table.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct snow_indoor_paint {
    uint32_t runs;      /* the level's runs */
    uint32_t cells;     /* cells painted, each once however many runs cover it */
    uint32_t clipped;   /* runs cut to the grid, or wholly outside it */
    uint32_t refused;   /* runs whose x0 is past their x1 */
} snow_indoor_paint_t;

/* Bytes of a bit set over a grid of `width` by `height` cells. */
uint32_t snow_indoor_bytes(uint32_t width, uint32_t height);

/* Clears `bits` and paints `level`'s runs of `runs` into it. */
void snow_indoor_paint(const snow_indoor_run_t *runs, uint32_t count, uint32_t level,
                       uint32_t width, uint32_t height, uint8_t *bits,
                       snow_indoor_paint_t *out);

/* Whether the cell of (x, y), truncated toward zero, is painted. False outside the grid, for a
 * coordinate that is not a number, and with no bits. */
bool snow_indoor_at(const uint8_t *bits, uint32_t width, uint32_t height, float x, float y);

#endif /* SNOW_MODE_SNOW_INDOOR_H */
