/* snow_cutout.c: see snow_cutout.h. */
#include "snow_cutout.h"

#include "common/memory.h"
#include "common/numeric.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

/* The world record: how many materials, the materials, and the pages (0x0041B215, 0x0041B086). */
#define WORLD_MATERIAL_COUNT 0xB0u
#define WORLD_MATERIALS      0xB8u
#define WORLD_PAGE_COUNT     0xBCu
#define WORLD_PAGES          0xC4u

/* A material is four corners (u, v) and the number of its page. */
#define MATERIAL_STRIDE      0x28u
typedef struct material {
    float    uv[8];
    uint32_t page;
    uint32_t flags;
} material_t;
_Static_assert(sizeof(material_t) == MATERIAL_STRIDE, "bapMat is 0x28 bytes");

/* A page is an rdMaterial; its texture block (+0xB0) has the surface of its first level (+0x1C),
 * and that one its size, its bytes in all and the texels, a byte each (0x0040EC33). */
#define PAGE_TEXTURE         0xB0u
#define TEXTURE_SURFACE      0x1Cu
#define SURFACE_WIDTH        0x0Cu
#define SURFACE_TEXELS       0x5Cu
#define PAGE_SIDE_MOST       1024u

#define MATERIALS_MOST       4096u

typedef enum verdict {
    VERDICT_NONE = 0,
    VERDICT_SOLID,
    VERDICT_CUTOUT
} verdict_t;

static struct {
    uintptr_t world;
    uint32_t  level;
    uint32_t  materials;        /* the engine's array */
    uint32_t  count;
    uint32_t  pages;
    uint8_t   verdict[MATERIALS_MOST];
} cut;

bool snow_cutout_patch(const float uv[8], uint32_t width, uint32_t height, uint32_t patch[4])
{
    const float size[2] = { (float)width, (float)height };
    uint32_t    axis;

    if (width == 0u || height == 0u) {
        return false;
    }
    for (axis = 0; axis < 2u; ++axis) {
        float    least = uv[axis];
        float    most = uv[axis];
        uint32_t side = (axis == 0u) ? width : height;
        uint32_t i;

        for (i = 0; i < 4u; ++i) {
            float at = uv[2u * i + axis];

            if (!numeric_is_finite(at) || at < -0.01f || at > 1.01f) {
                return false;
            }
            least = fminf(least, at);
            most  = fmaxf(most, at);
        }
        least = numeric_clamp(floorf(least * size[axis] + 0.5f), 0.0f, size[axis] - 1.0f);
        most  = numeric_clamp(floorf(most * size[axis] + 0.5f), least + 1.0f, size[axis]);
        patch[axis]      = (uint32_t)least;
        patch[axis + 2u] = ((uint32_t)most < side) ? (uint32_t)most : side;
    }
    return true;
}

uint32_t snow_cutout_clear(const uint8_t *texels, uint32_t count)
{
    uint32_t clear = 0;
    uint32_t i;

    for (i = 0; i < count; ++i) {
        clear += (texels[i] == 0u) ? 1u : 0u;
    }
    return clear;
}

void snow_cutout_begin(uintptr_t world, uint32_t level)
{
    uint32_t materials = 0;

    if (!memory_try_read(world + WORLD_MATERIALS, &materials, sizeof materials)) {
        cut.world = 0u;
        cut.count = 0u;
        return;
    }
    if (cut.world == world && cut.level == level && cut.materials == materials) {
        return;
    }
    memset(&cut, 0, sizeof cut);
    cut.world     = world;
    cut.level     = level;
    cut.materials = materials;
    if (!memory_try_read(world + WORLD_MATERIAL_COUNT, &cut.count, sizeof cut.count) ||
        !memory_try_read(world + WORLD_PAGE_COUNT, &cut.pages, sizeof cut.pages)) {
        cut.count = 0u;
    }
}

/* Where the page's texels are and how many, a row after the other with nothing between them. */
static bool page_texels(uint32_t page, uint32_t size[2], uint32_t *texels)
{
    uint32_t record = 0;
    uint32_t texture = 0;
    uint32_t surface = 0;
    uint32_t measure[3];        /* width, height, bytes */

    if (page >= cut.pages ||
        !memory_try_read(cut.world + WORLD_PAGES + page * 4u, &record, sizeof record) ||
        record == 0u ||
        !memory_try_read(record + PAGE_TEXTURE, &texture, sizeof texture) || texture == 0u ||
        !memory_try_read(texture + TEXTURE_SURFACE, &surface, sizeof surface) || surface == 0u ||
        !memory_try_read(surface + SURFACE_WIDTH, measure, sizeof measure) ||
        !memory_try_read(surface + SURFACE_TEXELS, texels, sizeof *texels) || *texels == 0u) {
        return false;
    }
    size[0] = measure[0];
    size[1] = measure[1];
    return measure[0] > 0u && measure[0] <= PAGE_SIDE_MOST && measure[1] > 0u &&
           measure[1] <= PAGE_SIDE_MOST && measure[2] == measure[0] * measure[1];
}

static bool has_holes(uint32_t index)
{
    material_t material;
    uint8_t    row[PAGE_SIDE_MOST];
    uint32_t   size[2];
    uint32_t   patch[4];
    uint32_t   texels = 0;
    uint32_t   across;
    uint32_t   clear = 0;
    uint32_t   y;

    if (!memory_try_read(cut.materials + index * MATERIAL_STRIDE, &material, sizeof material) ||
        !page_texels(material.page, size, &texels) ||
        !snow_cutout_patch(material.uv, size[0], size[1], patch)) {
        return false;
    }
    across = patch[2] - patch[0];
    for (y = patch[1]; y < patch[3]; ++y) {
        if (!memory_try_read(texels + y * size[0] + patch[0], row, across)) {
            return false;
        }
        clear += snow_cutout_clear(row, across);
    }
    return (float)clear > SNOW_CUTOUT_SHARE * (float)(across * (patch[3] - patch[1]));
}

bool snow_cutout_is(int32_t material)
{
    uint32_t index = (uint32_t)material;

    if (material < 0 || index >= cut.count || index >= MATERIALS_MOST) {
        return false;
    }
    if (cut.verdict[index] == VERDICT_NONE) {
        cut.verdict[index] = (uint8_t)(has_holes(index) ? VERDICT_CUTOUT : VERDICT_SOLID);
    }
    return cut.verdict[index] == VERDICT_CUTOUT;
}
