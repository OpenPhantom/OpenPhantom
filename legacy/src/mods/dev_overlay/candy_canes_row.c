/* candy_canes_row.c: see candy_canes_row.h. The clamp is the snow rows' own (snow_tuning_row.h). */
#include "candy_canes_row.h"

#include "snow_tuning_row.h"

#include "common/ini.h"

#include <windows.h>

#include <math.h>
#include <stdint.h>

#define CANES_SECTION      "candy_canes"
#define CANES_KEY          "CandyCanes"
#define STRAIGHT_KEY       "StraightEnd"
#define OWN_KEY            "OwnColours"
#define STRIPES_KEY        "Stripes"
#define THICKNESS_KEY      "Thickness"
#define CANES_MODULE       "candy_canes.dll"

#define THICKNESS_DECIMALS 2

/* Off when the key is absent, the same default candy_canes.dll reads. */
bool candy_canes_row_get(void)
{
    return ini_read_bool(CANES_SECTION, CANES_KEY, false);
}

bool candy_canes_row_set(bool enabled)
{
    return ini_write_int(CANES_SECTION, CANES_KEY, enabled ? 1 : 0);
}

bool candy_canes_straight_get(void)
{
    return ini_read_bool(CANES_SECTION, STRAIGHT_KEY, CANES_STRAIGHT_STANDARD);
}

bool candy_canes_straight_set(bool straight)
{
    return ini_write_int(CANES_SECTION, STRAIGHT_KEY, straight ? 1 : 0);
}

bool candy_canes_own_get(void)
{
    return ini_read_bool(CANES_SECTION, OWN_KEY, CANES_OWN_STANDARD);
}

bool candy_canes_own_set(bool own)
{
    return ini_write_int(CANES_SECTION, OWN_KEY, own ? 1 : 0);
}

bool candy_canes_stripes_get(float *out)
{
    float stripes = (float)ini_read_int(CANES_SECTION, STRIPES_KEY,
                                        (int32_t)CANES_STRIPES_STANDARD);

    *out = snow_tuning_clamp(stripes, CANES_STRIPES_LEAST, CANES_STRIPES_MOST,
                             CANES_STRIPES_STANDARD);
    return true;
}

bool candy_canes_stripes_set(float value)
{
    float stripes = snow_tuning_clamp(value, CANES_STRIPES_LEAST, CANES_STRIPES_MOST,
                                      CANES_STRIPES_STANDARD);

    return ini_write_int(CANES_SECTION, STRIPES_KEY, (int32_t)floorf(stripes + 0.5f));
}

bool candy_canes_thickness_get(float *out)
{
    *out = snow_tuning_clamp(ini_read_float(CANES_SECTION, THICKNESS_KEY,
                                            CANES_THICKNESS_STANDARD),
                             CANES_THICKNESS_LEAST, CANES_THICKNESS_MOST,
                             CANES_THICKNESS_STANDARD);
    return true;
}

bool candy_canes_thickness_set(float value)
{
    return ini_write_float(CANES_SECTION, THICKNESS_KEY,
                           snow_tuning_clamp(value, CANES_THICKNESS_LEAST, CANES_THICKNESS_MOST,
                                             CANES_THICKNESS_STANDARD),
                           THICKNESS_DECIMALS);
}

bool candy_canes_reset(void)
{
    bool straight = candy_canes_straight_set(CANES_STRAIGHT_STANDARD);
    bool own = candy_canes_own_set(CANES_OWN_STANDARD);
    bool stripes = candy_canes_stripes_set(CANES_STRIPES_STANDARD);
    bool thickness = candy_canes_thickness_set(CANES_THICKNESS_STANDARD);

    return straight && own && stripes && thickness;
}

bool candy_canes_row_available(void)
{
    /* Asked each time the row is built, a handful of times a second while the panel is open. */
    return GetModuleHandleA(CANES_MODULE) != NULL;
}
