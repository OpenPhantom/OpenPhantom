/* snow_indoor_table.c: see snow_indoor_table.h.
 *
 * The hand-marked interiors, empty as shipped. Entries are made with a local painting tool that
 * shows a level's grid from above and writes the painted cells out as runs, in the form below;
 * nothing in them is taken from the game's files beyond grid coordinates. Paste the tool's
 * output between the braces, in front of the end marker, which keeps the array valid C while it
 * is empty and is skipped wherever it stands:
 *
 *     { SNOW_LEVEL_QUEEN, 120, 64, 71 },
 *
 * A run outside its level's grid is cut to the grid, and one whose x0 is past its x1 is refused;
 * the log counts both when the level is played.
 */
#include "snow_indoor_table.h"

static const snow_indoor_run_t SNOW_INDOOR_RUNS[] = {
    { SNOW_INDOOR_END, 0, 0, 0 }
};

const snow_indoor_run_t *snow_indoor_table(uint32_t *count)
{
    *count = (uint32_t)(sizeof SNOW_INDOOR_RUNS / sizeof SNOW_INDOOR_RUNS[0]);
    return SNOW_INDOOR_RUNS;
}
