/* snow_cutout.c: which floor pictures have holes in them, against the real snow_cutout.c.
 *
 * A world, its materials and one page stand in memory laid out as the engine lays them. What would
 * be silent if it were wrong: snow over leaves and invisible floors, solid floors left bare, and a
 * level judged by the one before it.
 */
#include "unittest.h"

#include "snow_cutout.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define SIDE 32u

static uint8_t texels[SIDE * SIDE];
static uint8_t surface[0xE8];
static uint8_t texture[0x3DC];
static uint8_t page[0xB8];
static uint8_t world[0x200];
static uint8_t materials[4][0x28];

static void put(uint8_t *record, uint32_t offset, uint32_t value)
{
    memcpy(record + offset, &value, sizeof value);
}

static uint32_t address(const void *pointer)
{
    return (uint32_t)(uintptr_t)pointer;
}

/* A material over the square from (x0, y0) to (x1, y1), in texels. */
static void material(uint32_t index, float x0, float y0, float x1, float y1, uint32_t on_page)
{
    const float uv[8] = { x0 / SIDE, y0 / SIDE, x1 / SIDE, y0 / SIDE,
                          x1 / SIDE, y1 / SIDE, x0 / SIDE, y1 / SIDE };

    memcpy(materials[index], uv, sizeof uv);
    put(materials[index], 0x20u, on_page);
}

/* The left half solid, the right half clear, with one clear texel in the left. */
static void build(void)
{
    uint32_t i;

    for (i = 0; i < SIDE * SIDE; ++i) {
        texels[i] = (i % SIDE < SIDE / 2u) ? 7u : 0u;
    }
    texels[0] = 0u;
    put(surface, 0x0Cu, SIDE);
    put(surface, 0x10u, SIDE);
    put(surface, 0x14u, SIDE * SIDE);
    put(surface, 0x5Cu, address(texels));
    put(texture, 0x1Cu, address(surface));
    put(page, 0xB0u, address(texture));
    put(world, 0xB0u, 4u);
    put(world, 0xB8u, address(materials));
    put(world, 0xBCu, 1u);
    put(world, 0xC4u, address(page));
    material(0u, 0.0f, 0.0f, 16.0f, 32.0f, 0u);     /* solid but for one texel */
    material(1u, 16.0f, 0.0f, 32.0f, 32.0f, 0u);    /* invisible */
    material(2u, 8.0f, 0.0f, 20.0f, 32.0f, 0u);     /* a third of it clear */
    material(3u, 0.0f, 0.0f, 32.0f, 32.0f, 5u);     /* a page the level does not have */
}

static void test_patch(void)
{
    const float whole[8] = { 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f };
    const float point[8] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
    const float broken[8] = { NAN, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f };
    const float outside[8] = { 0.0f, 0.0f, 3.0f, 0.0f, 3.0f, 1.0f, 0.0f, 1.0f };
    uint32_t    patch[4] = { 9u, 9u, 9u, 9u };

    ut_section("the patch of a page");
    ut_check(snow_cutout_patch(whole, 64u, 32u, patch) && patch[0] == 0u && patch[1] == 0u &&
                 patch[2] == 64u && patch[3] == 32u,
             "four corners take in the whole page");
    ut_check(snow_cutout_patch(point, 64u, 32u, patch) && patch[0] == 63u && patch[2] == 64u &&
                 patch[1] == 31u && patch[3] == 32u,
             "corners in one point are one texel, inside the page");
    ut_check(!snow_cutout_patch(broken, 64u, 32u, patch) &&
                 !snow_cutout_patch(outside, 64u, 32u, patch) &&
                 !snow_cutout_patch(whole, 0u, 32u, patch),
             "a corner that is no number or outside, or a page with no size, is refused");
}

static void test_materials(void)
{
    ut_section("the materials of a level");
    build();
    snow_cutout_begin((uintptr_t)world, 1u);
    ut_check(!snow_cutout_is(0), "a solid floor with one clear texel carries snow");
    ut_check(snow_cutout_is(1), "an invisible one does not");
    ut_check(snow_cutout_is(2), "nor one with holes");
    ut_check(!snow_cutout_is(3) && !snow_cutout_is(4) && !snow_cutout_is(-1),
             "a page or a material that is not there is taken for solid");

    ut_section("the next level");
    memset(texels, 7, sizeof texels);
    snow_cutout_begin((uintptr_t)world, 1u);
    ut_check(snow_cutout_is(1), "within a level a material is counted once");
    snow_cutout_begin((uintptr_t)world, 2u);
    ut_check(!snow_cutout_is(1), "and a level start counts it again");
    put(surface, 0x14u, 5u);
    snow_cutout_begin((uintptr_t)world, 3u);
    memset(texels, 0, sizeof texels);
    ut_check(!snow_cutout_is(1), "a page whose size does not add up is never read");
}

int main(void)
{
    test_patch();
    test_materials();
    return ut_summary("the floors with holes");
}
