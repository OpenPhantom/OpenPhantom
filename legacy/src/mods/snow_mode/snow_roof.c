/* snow_roof.c: see snow_roof.h. */
#include "snow_roof.h"

#include "common/numeric.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>

bool snow_roof_make(const float corner[][3], uint32_t corners, const float normal[3],
                    snow_roof_t *out)
{
    float    length;
    float    top;
    uint32_t i;

    if (corner == NULL || normal == NULL || out == NULL || corners < 3u || corners > 4u) {
        return false;
    }
    length = sqrtf(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
    if (!(length > 1e-6f) || !numeric_is_finite(length)) {
        return false;
    }
    for (i = 0; i < 3u; ++i) {
        out->normal[i] = normal[i] / length;
    }
    if (!(fabsf(out->normal[2]) > SNOW_ROOF_LEAST_SLOPE)) {
        return false;
    }
    top = corner[0][2];
    for (i = 0; i < corners; ++i) {
        if (!numeric_is_finite(corner[i][0]) || !numeric_is_finite(corner[i][1]) ||
            !numeric_is_finite(corner[i][2])) {
            return false;
        }
        out->x[i] = corner[i][0];
        out->y[i] = corner[i][1];
        top = (corner[i][2] > top) ? corner[i][2] : top;
    }
    out->offset  = -(out->normal[0] * corner[0][0] + out->normal[1] * corner[0][1] +
                     out->normal[2] * corner[0][2]);
    out->top     = top;
    out->corners = (uint8_t)corners;
    return true;
}

bool snow_roof_contains(const snow_roof_t *roof, float x, float y)
{
    bool     inside = false;
    uint32_t i;
    uint32_t j = (uint32_t)roof->corners - 1u;

    for (i = 0; i < roof->corners; j = i++) {
        float yi = roof->y[i];
        float yj = roof->y[j];

        if ((yi > y) != (yj > y)) {
            float cross = roof->x[i] + (y - yi) * (roof->x[j] - roof->x[i]) / (yj - yi);

            if (x < cross) {
                inside = !inside;
            }
        }
    }
    return inside;
}

float snow_roof_height(const snow_roof_t *roof, float x, float y)
{
    return -(roof->normal[0] * x + roof->normal[1] * y + roof->offset) / roof->normal[2];
}

static bool shelters(const snow_roof_t *roof, float x, float y, float z, float least,
                     float most)
{
    float rise;

    if (roof->top < z + least || !snow_roof_contains(roof, x, y)) {
        return false;
    }
    rise = snow_roof_height(roof, x, y) - z;
    return rise >= least && rise <= most;
}

bool snow_roof_cell(const snow_roof_index_t *index, float x, float y, uint32_t *cell)
{
    int32_t column;
    int32_t row;

    if (!(x >= 0.0f) || !(y >= 0.0f) || !(x < (float)index->width) ||
        !(y < (float)index->height)) {
        return false;
    }
    column = (int32_t)x;
    row    = (int32_t)y;
    *cell  = (uint32_t)column + (uint32_t)row * index->width;
    return true;
}

bool snow_roof_above(const snow_roof_index_t *index, float x, float y, float z, float least,
                     float most)
{
    uint32_t cell;
    uint32_t i;

    if (!numeric_is_finite(z) || !snow_roof_cell(index, x, y, &cell) ||
        index->cell_top[cell] < z + least) {
        return false;
    }
    for (i = index->cell_start[cell]; i < index->cell_start[cell + 1u]; ++i) {
        if (shelters(&index->roofs[index->cell_roofs[i]], x, y, z, least, most)) {
            return true;
        }
    }
    return false;
}

bool snow_roof_above_any(const snow_roof_t *roofs, uint32_t count, float x, float y, float z,
                         float least, float most)
{
    uint32_t i;

    if (!numeric_is_finite(x) || !numeric_is_finite(y) || !numeric_is_finite(z)) {
        return false;
    }
    for (i = 0; i < count; ++i) {
        if (shelters(&roofs[i], x, y, z, least, most)) {
            return true;
        }
    }
    return false;
}

bool snow_ptr_map_init(snow_ptr_map_t *map, uint32_t *keys, uint32_t *values,
                       uint32_t capacity)
{
    if (map == NULL || keys == NULL || values == NULL || capacity < 2u ||
        (capacity & (capacity - 1u)) != 0u) {
        return false;
    }
    map->keys   = keys;
    map->values = values;
    map->mask   = capacity - 1u;
    map->count  = 0u;
    return true;
}

/* Addresses are four byte aligned and spaced by 0x40, so the low bits carry nothing; the
 * multiply spreads the rest over the table. */
static uint32_t slot_of(const snow_ptr_map_t *map, uint32_t key)
{
    return ((key >> 2) * 2654435761u) & map->mask;
}

bool snow_ptr_map_put(snow_ptr_map_t *map, uint32_t key, uint32_t value)
{
    uint32_t at;

    if (key == 0u) {
        return false;
    }
    for (at = slot_of(map, key); map->keys[at] != 0u; at = (at + 1u) & map->mask) {
        if (map->keys[at] == key) {
            map->values[at] = value;
            return true;
        }
    }
    if ((map->count + 1u) * 2u > map->mask + 1u) {
        return false;
    }
    map->keys[at]   = key;
    map->values[at] = value;
    ++map->count;
    return true;
}

bool snow_ptr_map_get(const snow_ptr_map_t *map, uint32_t key, uint32_t *value)
{
    uint32_t at;

    if (key == 0u || map->keys == NULL) {
        return false;
    }
    for (at = slot_of(map, key); map->keys[at] != 0u; at = (at + 1u) & map->mask) {
        if (map->keys[at] == key) {
            if (value != NULL) {
                *value = map->values[at];
            }
            return true;
        }
    }
    return false;
}

uint32_t snow_ptr_map_capacity(uint32_t count)
{
    uint32_t capacity = 2u;

    if (count > 0x40000000u) {
        return 0u;
    }
    while (capacity < count * 2u) {
        capacity *= 2u;
    }
    return capacity;
}
