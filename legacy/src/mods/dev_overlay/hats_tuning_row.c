/* hats_tuning_row.c: see hats_tuning_row.h. The clamp, the typed text and the chips are the snow
 * rows' own (snow_tuning_row.h), which already answer the same questions for the same group. */
#include "hats_tuning_row.h"

#include "snow_tuning_row.h"

#include "common/ini.h"

#include <math.h>
#include <stdint.h>

#define HATS_SECTION    "santa_hats"
#define SIZE_KEY        "HatSize"
#define FOLD_KEY        "HatFold"
#define FLOP_KEY        "HatFlop"
#define BOBBLE_KEY      "BobbleSize"

/* Two decimals: the finest step any of the three scale rows moves by is 0.01. */
#define SCALE_DECIMALS  2

static bool read_scale(const char *key, float least, float most, float standard, float *out)
{
    *out = snow_tuning_clamp(ini_read_float(HATS_SECTION, key, standard), least, most, standard);
    return true;
}

static bool write_scale(const char *key, float least, float most, float standard, float value)
{
    return ini_write_float(HATS_SECTION, key, snow_tuning_clamp(value, least, most, standard),
                           SCALE_DECIMALS);
}

bool hats_size_row_get(float *out)
{
    return read_scale(SIZE_KEY, HATS_SIZE_LEAST, HATS_SIZE_MOST, HATS_SIZE_STANDARD, out);
}

bool hats_size_row_set(float value)
{
    return write_scale(SIZE_KEY, HATS_SIZE_LEAST, HATS_SIZE_MOST, HATS_SIZE_STANDARD, value);
}

/* santa_hats.dll reads the fold as a float, so the row does too; it writes whole degrees, the
 * row's step. */
bool hats_fold_row_get(float *out)
{
    return read_scale(FOLD_KEY, HATS_FOLD_LEAST, HATS_FOLD_MOST, HATS_FOLD_STANDARD, out);
}

bool hats_fold_row_set(float value)
{
    float degrees = snow_tuning_clamp(value, HATS_FOLD_LEAST, HATS_FOLD_MOST, HATS_FOLD_STANDARD);

    return ini_write_int(HATS_SECTION, FOLD_KEY, (int32_t)floorf(degrees + 0.5f));
}

bool hats_flop_row_get(float *out)
{
    return read_scale(FLOP_KEY, HATS_FLOP_LEAST, HATS_FLOP_MOST, HATS_FLOP_STANDARD, out);
}

bool hats_flop_row_set(float value)
{
    return write_scale(FLOP_KEY, HATS_FLOP_LEAST, HATS_FLOP_MOST, HATS_FLOP_STANDARD, value);
}

bool hats_bobble_row_get(float *out)
{
    return read_scale(BOBBLE_KEY, HATS_BOBBLE_LEAST, HATS_BOBBLE_MOST, HATS_BOBBLE_STANDARD, out);
}

bool hats_bobble_row_set(float value)
{
    return write_scale(BOBBLE_KEY, HATS_BOBBLE_LEAST, HATS_BOBBLE_MOST, HATS_BOBBLE_STANDARD,
                       value);
}

bool hats_tuning_reset(void)
{
    bool size = hats_size_row_set(HATS_SIZE_STANDARD);
    bool fold = hats_fold_row_set(HATS_FOLD_STANDARD);
    bool flop = hats_flop_row_set(HATS_FLOP_STANDARD);
    bool bobble = hats_bobble_row_set(HATS_BOBBLE_STANDARD);

    return size && fold && flop && bobble;
}
