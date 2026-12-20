/* snow_roof.c: the geometry of "is there a roof above this point", against the real module.
 *
 * A synthetic level of four by four cells with one ceiling over its middle four stands in for
 * the engine's grid. What would be silent if it were wrong: a wall taken for a roof, a floor
 * taken for its own roof, a sky box taken for one, a point outside the grid read as some cell,
 * and an address lost in the set that marks the covered floors.
 */
#include "unittest.h"

#include "snow_roof.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static float not_a_number(void)
{
    uint32_t bits = 0x7FC00000u;
    float    value;

    memcpy(&value, &bits, sizeof value);
    return value;
}

/* A ceiling at z = 5 over x and y from 1 to 3, facing down. */
static const float CEILING[4][3] = { { 1, 1, 5 }, { 3, 1, 5 }, { 3, 3, 5 }, { 1, 3, 5 } };
static const float DOWN[3] = { 0.0f, 0.0f, -2.0f };

static void test_making(void)
{
    snow_roof_t    roof;
    float          bad[4][3];
    const float    wall[3] = { 1.0f, 0.0f, 0.0f };
    const float    nearly_wall[3] = { 0.0f, 0.995f, 0.0998f };
    const float    zero[3] = { 0.0f, 0.0f, 0.0f };
    const float    slope[3] = { -1.0f, 0.0f, 1.0f };
    const float    ramp[3][3] = { { 0, 0, 0 }, { 4, 0, 4 }, { 0, 4, 0 } };

    ut_section("what makes a roof");
    ut_check(snow_roof_make(CEILING, 4u, DOWN, &roof) && roof.corners == 4u && roof.top == 5.0f,
             "a ceiling of four corners is a roof, its top at 5");
    ut_near(roof.normal[2], -1.0, 1e-6, "and its normal is made unit");
    ut_check(snow_roof_make(CEILING, 3u, DOWN, &roof), "three corners make one too");
    ut_check(!snow_roof_make(CEILING, 2u, DOWN, &roof), "two corners do not");
    ut_check(!snow_roof_make(CEILING, 5u, DOWN, &roof), "nor five");
    ut_check(!snow_roof_make(CEILING, 4u, wall, &roof), "a wall is no roof");
    ut_check(!snow_roof_make(CEILING, 4u, nearly_wall, &roof),
             "nor a face within a tenth of upright");
    ut_check(!snow_roof_make(CEILING, 4u, zero, &roof), "nor a face with no normal");
    memcpy(bad, CEILING, sizeof bad);
    bad[2][0] = not_a_number();
    ut_check(!snow_roof_make((const float (*)[3])bad, 4u, DOWN, &roof),
             "nor one with a corner that is not a number");
    ut_check(snow_roof_make(ramp, 3u, slope, &roof), "a ramp rising with x is a roof");
    ut_near(snow_roof_height(&roof, 2.0f, 1.0f), 2.0, 1e-5, "and its height is its plane's");
}

static void test_containing(void)
{
    snow_roof_t roof;

    ut_section("inside, seen from above");
    (void)snow_roof_make(CEILING, 4u, DOWN, &roof);
    ut_check(snow_roof_contains(&roof, 2.0f, 2.0f), "the middle is inside");
    ut_check(snow_roof_contains(&roof, 1.01f, 2.99f), "a point just inside a corner is inside");
    ut_check(!snow_roof_contains(&roof, 0.99f, 2.0f), "a point just past the left edge is not");
    ut_check(!snow_roof_contains(&roof, 2.0f, 3.01f), "nor one just past the far edge");
    ut_check(!snow_roof_contains(&roof, not_a_number(), 2.0f), "nor a point that is not one");
}

/* The synthetic grid: cells (1,1), (2,1), (1,2) and (2,2) list the ceiling. */
static snow_roof_t       roofs[1];
static uint32_t          cell_start[17];
static uint32_t          cell_roofs[4];
static float             cell_top[16];
static snow_roof_index_t grid;

static void build_grid(void)
{
    uint32_t c;
    uint32_t total = 0;

    (void)snow_roof_make(CEILING, 4u, DOWN, &roofs[0]);
    for (c = 0; c < 16u; ++c) {
        uint32_t x = c % 4u;
        uint32_t y = c / 4u;

        cell_start[c] = total;
        cell_top[c]   = -3.0e38f;
        if (x >= 1u && x <= 2u && y >= 1u && y <= 2u) {
            cell_roofs[total++] = 0u;
            cell_top[c] = roofs[0].top;
        }
    }
    cell_start[16]  = total;
    grid.width      = 4u;
    grid.height     = 4u;
    grid.cell_start = cell_start;
    grid.cell_roofs = cell_roofs;
    grid.cell_top   = cell_top;
    grid.roofs      = roofs;
}

static void test_the_grid(void)
{
    uint32_t cell = 99u;

    ut_section("the grid");
    build_grid();
    ut_check(snow_roof_cell(&grid, 3.99f, 3.99f, &cell) && cell == 15u,
             "a point is in the cell of its truncated x and y, x the fast axis");
    ut_check(!snow_roof_cell(&grid, 4.0f, 0.0f, &cell), "x at the width is outside the grid");
    ut_check(!snow_roof_cell(&grid, -0.5f, 2.0f, &cell), "a negative x is outside it");
    ut_check(!snow_roof_cell(&grid, not_a_number(), 2.0f, &cell), "and so is a NaN");

    ut_check(snow_roof_above(&grid, 2.0f, 2.0f, 0.0f, SNOW_ROOF_CLEARANCE, SNOW_ROOF_REACH),
             "a floor at 0 under the ceiling at 5 is sheltered");
    ut_check(!snow_roof_above(&grid, 2.0f, 2.0f, 4.8f, SNOW_ROOF_CLEARANCE, SNOW_ROOF_REACH),
             "a face 0.2 under it is the roof itself or a step, not sheltered");
    ut_check(snow_roof_above(&grid, 2.0f, 2.0f, 4.7f, SNOW_ROOF_CLEARANCE, SNOW_ROOF_REACH),
             "0.3 under it is");
    ut_check(snow_roof_above(&grid, 2.0f, 2.0f, -3.0f, SNOW_ROOF_CLEARANCE, SNOW_ROOF_REACH),
             "8 units under it is sheltered still");
    ut_check(!snow_roof_above(&grid, 2.0f, 2.0f, -3.01f, SNOW_ROOF_CLEARANCE, SNOW_ROOF_REACH),
             "a little more than 8 is open sky");
    ut_check(!snow_roof_above(&grid, 2.0f, 2.0f, 6.0f, 0.0f, SNOW_ROOF_REACH),
             "a point above the ceiling is not under it");
    ut_check(!snow_roof_above(&grid, 0.5f, 0.5f, 0.0f, 0.0f, SNOW_ROOF_REACH),
             "a cell with no roof is open");
    ut_check(!snow_roof_above(&grid, 4.5f, 2.0f, 0.0f, 0.0f, SNOW_ROOF_REACH),
             "a point outside the grid is open sky");
    ut_check(!snow_roof_above(&grid, 2.0f, 2.0f, not_a_number(), 0.0f, SNOW_ROOF_REACH),
             "a height that is not a number is not sheltered");
    ut_check(snow_roof_above_any(roofs, 1u, 2.0f, 2.0f, 0.0f, 0.0f, SNOW_ROOF_REACH) &&
                 !snow_roof_above_any(roofs, 1u, 0.5f, 0.5f, 0.0f, 0.0f, SNOW_ROOF_REACH),
             "the plain list answers the same for the one cell the fallback reads");
}

static void test_the_set(void)
{
    uint32_t       keys[8];
    uint32_t       values[8];
    snow_ptr_map_t map;
    uint32_t       value = 0;
    uint32_t       i;
    bool           all = true;

    ut_section("the address set");
    ut_check(snow_ptr_map_capacity(0u) == 2u && snow_ptr_map_capacity(3u) == 8u &&
                 snow_ptr_map_capacity(4u) == 8u && snow_ptr_map_capacity(5u) == 16u,
             "a table is the power of two at least twice its entries");
    ut_check(snow_ptr_map_capacity(0x40000001u) == 0u, "one too many to fit is refused");
    ut_check(!snow_ptr_map_init(&map, keys, values, 6u), "a table not a power of two is refused");
    memset(keys, 0, sizeof keys);
    ut_check(snow_ptr_map_init(&map, keys, values, 8u), "a table of eight is taken");
    ut_check(!snow_ptr_map_put(&map, 0u, 1u), "the address 0 cannot be stored");
    for (i = 0; i < 4u; ++i) {
        ut_check(snow_ptr_map_put(&map, 0x006C0000u + i * 0x40u, i), "a face address is stored");
    }
    ut_check(!snow_ptr_map_put(&map, 0x006D0000u, 9u), "a fifth would fill it past half");
    ut_check(snow_ptr_map_put(&map, 0x006C0040u, 7u), "a stored address can be given a new number");
    for (i = 0; i < 4u; ++i) {
        all = all && snow_ptr_map_get(&map, 0x006C0000u + i * 0x40u, &value);
    }
    ut_check(all, "every address stored is found, slots 0x40 apart");
    ut_check(snow_ptr_map_get(&map, 0x006C0040u, &value) && value == 7u,
             "with its newest number");
    ut_check(!snow_ptr_map_get(&map, 0x006C0100u, NULL) && !snow_ptr_map_get(&map, 0u, NULL),
             "an address not stored, or 0, is not found");
}

int main(void)
{
    test_making();
    test_containing();
    test_the_grid();
    test_the_set();
    return ut_summary("snow roofs");
}
