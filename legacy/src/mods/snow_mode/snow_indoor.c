/* snow_indoor.c: see snow_indoor.h. */
#include "snow_indoor.h"

#include <stddef.h>
#include <string.h>

uint32_t snow_indoor_bytes(uint32_t width, uint32_t height)
{
    return (width * height + 7u) / 8u;
}

static bool set_bit(uint8_t *bits, uint32_t cell)
{
    uint8_t mask = (uint8_t)(1u << (cell % 8u));
    bool    was = (bits[cell / 8u] & mask) != 0u;

    bits[cell / 8u] = (uint8_t)(bits[cell / 8u] | mask);
    return !was;
}

void snow_indoor_paint(const snow_indoor_run_t *runs, uint32_t count, uint32_t level,
                       uint32_t width, uint32_t height, uint8_t *bits,
                       snow_indoor_paint_t *out)
{
    uint32_t i;

    memset(out, 0, sizeof *out);
    if (bits == NULL) {
        return;
    }
    memset(bits, 0, snow_indoor_bytes(width, height));
    for (i = 0; runs != NULL && i < count; ++i) {
        const snow_indoor_run_t *run = &runs[i];
        uint32_t                 last;
        uint32_t                 x;

        if (run->level != level) {
            continue;
        }
        ++out->runs;
        if (run->x0 > run->x1) {
            ++out->refused;
            continue;
        }
        if (run->y >= height || run->x0 >= width) {
            ++out->clipped;
            continue;
        }
        last = run->x1;
        if (last >= width) {
            last = width - 1u;
            ++out->clipped;
        }
        for (x = run->x0; x <= last; ++x) {
            if (set_bit(bits, x + (uint32_t)run->y * width)) {
                ++out->cells;
            }
        }
    }
}

bool snow_indoor_at(const uint8_t *bits, uint32_t width, uint32_t height, float x, float y)
{
    uint32_t cell;

    if (bits == NULL || !(x >= 0.0f) || !(y >= 0.0f) || !(x < (float)width) ||
        !(y < (float)height)) {
        return false;
    }
    cell = (uint32_t)x + (uint32_t)y * width;
    return (bits[cell / 8u] & (1u << (cell % 8u))) != 0u;
}
