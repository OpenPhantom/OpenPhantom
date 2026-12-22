/* fog_start_row.c: see fog_start_row.h. */
#include "fog_start_row.h"

#include "common/ini.h"
#include "common/numeric.h"

#define VIEW_DISTANCE_SECTION "view_distance_fix"
#define FOG_START_KEY         "FogStart"

static float fog_start_clamp(float value)
{
    return numeric_is_finite(value) ? numeric_clamp(value, FOG_START_MIN, FOG_START_MAX)
                                    : FOG_START_DEFAULT;
}

bool fog_start_row_get(float *out)
{
    *out = fog_start_clamp(ini_read_float(VIEW_DISTANCE_SECTION, FOG_START_KEY,
                                          FOG_START_DEFAULT));
    return true;
}

bool fog_start_row_set(float value)
{
    return ini_write_float(VIEW_DISTANCE_SECTION, FOG_START_KEY, fog_start_clamp(value), 2);
}

bool fog_start_row_standard(float *out)
{
    *out = FOG_START_DEFAULT;
    return true;
}
