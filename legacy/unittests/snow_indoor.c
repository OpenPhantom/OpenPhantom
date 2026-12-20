/* snow_indoor.c: the painted interiors as a bit a cell, against the real module and table.
 *
 * A synthetic table on a grid of 10 by 4 cells stands in for a painted level. What would be
 * silent if it were wrong: a run spilling into the next row past the grid's edge, another
 * level's runs painted into this one, a reversed run painted backwards over the whole row, and
 * a lookup outside the grid reading some other cell's bit.
 */
#include "unittest.h"

#include "snow_indoor.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define WIDTH  10u
#define HEIGHT 4u

static uint8_t bits[(WIDTH * HEIGHT + 7u) / 8u];

static float not_a_number(void)
{
    uint32_t value_bits = 0x7FC00000u;
    float    value;

    memcpy(&value, &value_bits, sizeof value);
    return value;
}

static const snow_indoor_run_t RUNS[] = {
    { SNOW_LEVEL_QUEEN, 1, 2, 4 },         /* three cells in row 1 */
    { SNOW_LEVEL_QUEEN, 1, 4, 5 },         /* overlaps the first by one */
    { SNOW_LEVEL_QUEEN, 0, 0, 0 },         /* the first cell of the grid */
    { SNOW_LEVEL_QUEEN, 3, 9, 9 },         /* the last */
    { SNOW_LEVEL_QUEEN, 2, 8, 12 },        /* runs past the right edge: cut to 8 and 9 */
    { SNOW_LEVEL_QUEEN, 4, 0, 3 },         /* a row past the bottom: wholly outside */
    { SNOW_LEVEL_QUEEN, 0, 10, 12 },       /* starts past the right edge: wholly outside */
    { SNOW_LEVEL_QUEEN, 0, 6, 5 },         /* reversed: refused */
    { 4u, 3, 0, 1 },                       /* the same level by number */
    { SNOW_LEVEL_ESPA, 2, 0, 3 },          /* another level's: not painted here */
    { SNOW_INDOOR_END, 0, 0, 0 }
};

static void test_painting(void)
{
    snow_indoor_paint_t result;

    ut_section("runs into bits");
    ut_check(snow_indoor_bytes(WIDTH, HEIGHT) == 5u, "forty cells take five bytes");
    memset(bits, 0xFF, sizeof bits);
    snow_indoor_paint(RUNS, (uint32_t)(sizeof RUNS / sizeof RUNS[0]), SNOW_LEVEL_QUEEN, WIDTH,
                      HEIGHT, bits, &result);
    ut_check(result.runs == 9u, "the level's nine runs are counted, the others' and the end not");
    ut_check(result.cells == 3u + 1u + 1u + 1u + 2u + 2u,
             "ten cells are painted, the overlapping one once");
    ut_check(result.clipped == 3u, "a run cut at the edge and two wholly outside are counted");
    ut_check(result.refused == 1u, "the reversed run is refused");

    ut_section("lookups");
    ut_check(snow_indoor_at(bits, WIDTH, HEIGHT, 0.0f, 0.0f), "the first cell is painted");
    ut_check(snow_indoor_at(bits, WIDTH, HEIGHT, 9.99f, 3.5f), "the last cell is painted");
    ut_check(snow_indoor_at(bits, WIDTH, HEIGHT, 2.0f, 1.0f) &&
                 snow_indoor_at(bits, WIDTH, HEIGHT, 5.9f, 1.9f) &&
                 !snow_indoor_at(bits, WIDTH, HEIGHT, 6.0f, 1.0f) &&
                 !snow_indoor_at(bits, WIDTH, HEIGHT, 1.9f, 1.0f),
             "a run's ends are inclusive and nothing past them is painted");
    ut_check(snow_indoor_at(bits, WIDTH, HEIGHT, 8.0f, 2.0f) &&
                 snow_indoor_at(bits, WIDTH, HEIGHT, 9.0f, 2.0f),
             "a run cut at the edge keeps its part inside the grid");
    ut_check(!snow_indoor_at(bits, WIDTH, HEIGHT, 0.0f, 2.0f),
             "another level's run paints nothing here");
    ut_check(snow_indoor_at(bits, WIDTH, HEIGHT, 0.0f, 3.0f) &&
                 snow_indoor_at(bits, WIDTH, HEIGHT, 1.0f, 3.0f) &&
                 !snow_indoor_at(bits, WIDTH, HEIGHT, 2.0f, 3.0f),
             "the level given by number paints its two cells and no more");
    ut_check(!snow_indoor_at(bits, WIDTH, HEIGHT, 5.0f, 0.0f) &&
                 !snow_indoor_at(bits, WIDTH, HEIGHT, 6.0f, 0.0f),
             "the reversed run painted nothing");
    ut_check(!snow_indoor_at(bits, WIDTH, HEIGHT, 10.0f, 0.0f) &&
                 !snow_indoor_at(bits, WIDTH, HEIGHT, 0.0f, 4.0f) &&
                 !snow_indoor_at(bits, WIDTH, HEIGHT, -0.5f, 0.0f),
             "a point outside the grid is never painted, not the next row's first cell");
    ut_check(!snow_indoor_at(bits, WIDTH, HEIGHT, not_a_number(), 0.0f),
             "nor a point that is not a number");
    ut_check(!snow_indoor_at(NULL, WIDTH, HEIGHT, 0.0f, 0.0f), "and with no bits nothing is");
}

static void test_the_shipped_table(void)
{
    uint32_t                 count = 0;
    const snow_indoor_run_t *runs = snow_indoor_table(&count);
    snow_indoor_paint_t      result;
    uint32_t                 level;
    uint32_t                 painted = 0;

    ut_section("the table as shipped");
    ut_check(runs != NULL && count == 1u && runs[0].level == SNOW_INDOOR_END,
             "it holds only the end marker");
    for (level = 0; level < SNOW_LEVEL_COUNT; ++level) {
        snow_indoor_paint(runs, count, level, WIDTH, HEIGHT, bits, &result);
        painted += result.cells + result.runs;
    }
    ut_check(painted == 0u, "so no level has a painted cell or a run");
    ut_check(SNOW_LEVEL_FEDSHIP == 0u && SNOW_LEVEL_QUEEN == 4u && SNOW_LEVEL_FINAL == 10u,
             "the level names are the level table's rows");
}

int main(void)
{
    test_painting();
    test_the_shipped_table();
    return ut_summary("snow indoor");
}
