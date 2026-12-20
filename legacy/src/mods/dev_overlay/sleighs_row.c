/* sleighs_row.c: see sleighs_row.h. The clamp is the snow rows' own (snow_tuning_row.h). */
#include "sleighs_row.h"

#include "overlay_key_name.h"
#include "snow_tuning_row.h"

#include "common/ini.h"
#include "common/text.h"

#include <windows.h>

#define SECTION      "santa_sleighs"
#define VEHICLES_KEY "Vehicles"
#define RIDE_KEY     "Ride"
#define FLIP_KEY     "FlipUpDown"
#define SPEED_KEY    "RideSpeed"
#define SPEED_PLACES 2

/* Both off when the key is absent, the same default the DLL reads. */
bool sleighs_vehicles_get(void)
{
    return ini_read_bool(SECTION, VEHICLES_KEY, false);
}

bool sleighs_vehicles_set(bool enabled)
{
    return ini_write_int(SECTION, VEHICLES_KEY, enabled ? 1 : 0);
}

bool sleighs_ride_get(void)
{
    return ini_read_bool(SECTION, RIDE_KEY, false);
}

bool sleighs_ride_set(bool enabled)
{
    return ini_write_int(SECTION, RIDE_KEY, enabled ? 1 : 0);
}

bool sleighs_flip_get(void)
{
    return ini_read_bool(SECTION, FLIP_KEY, false);
}

bool sleighs_flip_set(bool enabled)
{
    return ini_write_int(SECTION, FLIP_KEY, enabled ? 1 : 0);
}

void sleighs_ride_label(char *out, size_t size)
{
    char key[24];
    char button[16];

    overlay_key_name(ini_read_int(SECTION, "RideKey", SLEIGH_KEY_STANDARD), key, sizeof key);
    (void)ini_read_string(SECTION, "RideButton", SLEIGH_BUTTON_STANDARD, button, sizeof button);
    if (button[0] == '\0') {
        (void)text_format(out, size, "A sleigh to fly (key %s)", key);
    } else {
        (void)text_format(out, size, "A sleigh to fly (key %s, pad %s)", key, button);
    }
}

bool sleighs_speed_get(float *out)
{
    *out = snow_tuning_clamp(ini_read_float(SECTION, SPEED_KEY, SLEIGH_SPEED_STANDARD),
                             SLEIGH_SPEED_LEAST, SLEIGH_SPEED_MOST, SLEIGH_SPEED_STANDARD);
    return true;
}

bool sleighs_speed_set(float value)
{
    return ini_write_float(SECTION, SPEED_KEY,
                           snow_tuning_clamp(value, SLEIGH_SPEED_LEAST, SLEIGH_SPEED_MOST,
                                             SLEIGH_SPEED_STANDARD),
                           SPEED_PLACES);
}

bool sleighs_row_available(void)
{
    /* Asked each time the row is built, a handful of times a second while the panel is open. */
    return GetModuleHandleA("santa_sleighs.dll") != NULL;
}
