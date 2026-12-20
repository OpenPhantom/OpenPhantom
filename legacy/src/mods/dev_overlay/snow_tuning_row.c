/* snow_tuning_row.c: see snow_tuning_row.h. */
#include "snow_tuning_row.h"

#include "view_range_row.h"

#include "common/ini.h"
#include "common/numeric.h"
#include "common/text.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

#define SNOW_SECTION     "snow_mode"
#define FLAKES_KEY       "Flakes"
#define FLAKE_SIZE_KEY   "FlakeSize"
#define FALL_SPEED_KEY   "FallSpeed"
#define FLOOR_COVER_KEY  "FloorCover"

/* Two decimals: the finest step any of the three scale rows moves by is 0.01. */
#define SCALE_DECIMALS   2

float snow_tuning_clamp(float value, float least, float most, float standard)
{
    if (!numeric_is_finite(value)) {
        return standard;
    }
    return numeric_clamp(value, least, most);
}

bool snow_tuning_parse(const char *text, float *out)
{
    size_t length;

    if (text == NULL || out == NULL) {
        return false;
    }
    /* The shared parser accepts a trailing "x" for the draw distance; these rows have no unit,
     * so a number has to end in a digit, the test fov_row.c makes for the same reason. It runs
     * first so that nothing is written through `out` when it fails. */
    length = strlen(text);
    if (length == 0u || text[length - 1u] < '0' || text[length - 1u] > '9') {
        return false;
    }
    return view_range_row_parse(text, out);
}

void snow_tuning_format_count(float value, char *out, size_t size)
{
    if (out == NULL || size == 0u) {
        return;
    }
    text_format(out, size, "%d", (int)floorf(value + 0.5f));
}

void snow_tuning_format_scale(float value, char *out, size_t size)
{
    if (out == NULL || size == 0u) {
        return;
    }
    text_format(out, size, "%.2f", (double)value);
}

/* snow_mode.dll reads the count with the integer reader, so the row does too: a file holding
 * "700.5" reads as 700 at both ends. */
bool snow_flakes_row_get(float *out)
{
    int32_t count = ini_read_int(SNOW_SECTION, FLAKES_KEY, (int32_t)SNOW_FLAKES_STANDARD);

    *out = snow_tuning_clamp((float)count, SNOW_FLAKES_LEAST, SNOW_FLAKES_MOST,
                             SNOW_FLAKES_STANDARD);
    return true;
}

bool snow_flakes_row_set(float value)
{
    float count = snow_tuning_clamp(value, SNOW_FLAKES_LEAST, SNOW_FLAKES_MOST,
                                    SNOW_FLAKES_STANDARD);

    return ini_write_int(SNOW_SECTION, FLAKES_KEY, (int32_t)floorf(count + 0.5f));
}

static bool read_scale(const char *key, float least, float most, float standard, float *out)
{
    *out = snow_tuning_clamp(ini_read_float(SNOW_SECTION, key, standard), least, most, standard);
    return true;
}

static bool write_scale(const char *key, float least, float most, float standard, float value)
{
    return ini_write_float(SNOW_SECTION, key, snow_tuning_clamp(value, least, most, standard),
                           SCALE_DECIMALS);
}

bool snow_flake_size_row_get(float *out)
{
    return read_scale(FLAKE_SIZE_KEY, SNOW_FLAKE_SIZE_LEAST, SNOW_FLAKE_SIZE_MOST,
                      SNOW_FLAKE_SIZE_STANDARD, out);
}

bool snow_flake_size_row_set(float value)
{
    return write_scale(FLAKE_SIZE_KEY, SNOW_FLAKE_SIZE_LEAST, SNOW_FLAKE_SIZE_MOST,
                       SNOW_FLAKE_SIZE_STANDARD, value);
}

bool snow_fall_speed_row_get(float *out)
{
    return read_scale(FALL_SPEED_KEY, SNOW_FALL_SPEED_LEAST, SNOW_FALL_SPEED_MOST,
                      SNOW_FALL_SPEED_STANDARD, out);
}

bool snow_fall_speed_row_set(float value)
{
    return write_scale(FALL_SPEED_KEY, SNOW_FALL_SPEED_LEAST, SNOW_FALL_SPEED_MOST,
                       SNOW_FALL_SPEED_STANDARD, value);
}

bool snow_tuning_reset(void)
{
    bool flakes = snow_flakes_row_set(SNOW_FLAKES_STANDARD);
    bool size = snow_flake_size_row_set(SNOW_FLAKE_SIZE_STANDARD);
    bool speed = snow_fall_speed_row_set(SNOW_FALL_SPEED_STANDARD);
    bool cover = snow_floor_cover_row_set(SNOW_FLOOR_COVER_STANDARD);

    return flakes && size && speed && cover;
}

bool snow_floor_cover_row_get(float *out)
{
    return read_scale(FLOOR_COVER_KEY, SNOW_FLOOR_COVER_LEAST, SNOW_FLOOR_COVER_MOST,
                      SNOW_FLOOR_COVER_STANDARD, out);
}

bool snow_floor_cover_row_set(float value)
{
    return write_scale(FLOOR_COVER_KEY, SNOW_FLOOR_COVER_LEAST, SNOW_FLOOR_COVER_MOST,
                       SNOW_FLOOR_COVER_STANDARD, value);
}
