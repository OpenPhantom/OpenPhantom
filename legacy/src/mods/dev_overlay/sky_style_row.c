/* sky_style_row.c: see sky_style_row.h. */
#include "sky_style_row.h"

#include "common/ini.h"
#include "common/numeric.h"

#include <math.h>

#include <windows.h>

#define SKY_SECTION   "editor_b3d_compatibility"
#define SKY_KEY       "Sky"
#define VARIATION_KEY "SkyVariation"
#define REACH_KEY     "SkyReach"
#define SKY_MODULE    "editor_b3d_compatibility.dll"

/* In the sky DLL's order; a style is added at the end there and never renamed in place. */
static const char *const NAMES[SKY_STYLE_ENTRIES] = {
    "Level's own",
    "Clear day",
    "Golden hour",
    "Sunset",
    "Starry night",
    "Overcast",
    "Storm clouds",
    "Twin suns",
    "Alien dusk"
};

const char *sky_style_row_name(int32_t style)
{
    return (style >= 0 && style < SKY_STYLE_ENTRIES) ? NAMES[style] : NULL;
}

int32_t sky_style_row_get(void)
{
    int32_t style = ini_read_int(SKY_SECTION, SKY_KEY, SKY_STYLE_LEVELS_OWN);

    return (style >= 0 && style <= SKY_STYLE_COUNT) ? style : SKY_STYLE_LEVELS_OWN;
}

bool sky_style_row_set(int32_t style)
{
    if (style < 0 || style > SKY_STYLE_COUNT) {
        return false;
    }
    return ini_write_int(SKY_SECTION, SKY_KEY, style);
}

static float whole_clamp(float value, float least, float most, float standard)
{
    if (!numeric_is_finite(value)) {
        return standard;
    }
    return floorf(numeric_clamp(value, least, most) + 0.5f);
}

static float variation_clamp(float value)
{
    return whole_clamp(value, SKY_VARIATION_LEAST, SKY_VARIATION_MOST, SKY_VARIATION_STANDARD);
}

static float reach_clamp(float value)
{
    return whole_clamp(value, SKY_REACH_LEAST, SKY_REACH_MOST, SKY_REACH_STANDARD);
}

/* Read with the integer reader, as the sky DLL reads it, so a hand-written "7.5" is 7 at both
 * ends. */
bool sky_variation_row_get(float *out)
{
    int32_t variation = ini_read_int(SKY_SECTION, VARIATION_KEY, (int32_t)SKY_VARIATION_STANDARD);

    *out = variation_clamp((float)variation);
    return true;
}

bool sky_variation_row_set(float value)
{
    return ini_write_int(SKY_SECTION, VARIATION_KEY, (int32_t)variation_clamp(value));
}

bool sky_reach_row_get(float *out)
{
    int32_t reach = ini_read_int(SKY_SECTION, REACH_KEY, (int32_t)SKY_REACH_STANDARD);

    *out = reach_clamp((float)reach);
    return true;
}

bool sky_reach_row_set(float value)
{
    return ini_write_int(SKY_SECTION, REACH_KEY, (int32_t)reach_clamp(value));
}

bool sky_style_row_available(void)
{
    /* The loader puts every feature DLL in this one process, so a loaded module of that name is
     * the DLL itself. */
    return GetModuleHandleA(SKY_MODULE) != NULL;
}
