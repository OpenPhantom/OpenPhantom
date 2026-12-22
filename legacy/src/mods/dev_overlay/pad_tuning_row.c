/* pad_tuning_row.c: see pad_tuning_row.h. The clamp is the snow rows' own (snow_tuning_row.h). */
#include "pad_tuning_row.h"

#include "snow_tuning_row.h"

#include "common/ini.h"

#define WALK_SECTION    "enhanced_input"
#define WALK_KEY        "PadDeadzone"
#define LOOK_SECTION    "controller_input"
#define LOOK_KEY        "Deadzone"
#define RUMBLE_SECTION  "controller_input"
#define RUMBLE_KEY      "RumbleStrength"

/* The rows move by hundredths. */
#define DECIMALS        2

static float deadzone_get(const char *section, const char *key)
{
    return snow_tuning_clamp(ini_read_float(section, key, PAD_DEADZONE_STANDARD),
                             PAD_DEADZONE_LEAST, PAD_DEADZONE_MOST, PAD_DEADZONE_STANDARD);
}

static bool deadzone_set(const char *section, const char *key, float value)
{
    return ini_write_float(section, key,
                           snow_tuning_clamp(value, PAD_DEADZONE_LEAST, PAD_DEADZONE_MOST,
                                             PAD_DEADZONE_STANDARD), DECIMALS);
}

float walk_deadzone_row_get(void)
{
    return deadzone_get(WALK_SECTION, WALK_KEY);
}

bool walk_deadzone_row_set(float value)
{
    return deadzone_set(WALK_SECTION, WALK_KEY, value);
}

float look_deadzone_row_get(void)
{
    return deadzone_get(LOOK_SECTION, LOOK_KEY);
}

bool look_deadzone_row_set(float value)
{
    return deadzone_set(LOOK_SECTION, LOOK_KEY, value);
}

float rumble_strength_row_get(void)
{
    return snow_tuning_clamp(ini_read_float(RUMBLE_SECTION, RUMBLE_KEY, PAD_RUMBLE_STANDARD),
                             PAD_RUMBLE_LEAST, PAD_RUMBLE_MOST, PAD_RUMBLE_STANDARD);
}

bool rumble_strength_row_set(float value)
{
    return ini_write_float(RUMBLE_SECTION, RUMBLE_KEY,
                           snow_tuning_clamp(value, PAD_RUMBLE_LEAST, PAD_RUMBLE_MOST,
                                             PAD_RUMBLE_STANDARD), DECIMALS);
}
