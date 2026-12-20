/* festive_switches.c: see festive_switches.h. */
#include "festive_switches.h"

#include "candy_canes_row.h"
#include "hats_row.h"
#include "sleighs_row.h"
#include "snow_row.h"
#include "snowballs_row.h"

#include "common/ini.h"

#include <windows.h>

#include <stdio.h>

/* Each is off when its key is absent, the same default its DLL reads. Whether a DLL is loaded is
 * asked each time the row is built, a handful of times a second while the panel is open. */

bool presents_row_get(void)
{
    return ini_read_bool("presents", "Presents", false);
}

bool presents_row_set(bool enabled)
{
    return ini_write_int("presents", "Presents", enabled ? 1 : 0);
}

bool presents_row_available(void)
{
    return GetModuleHandleA("presents.dll") != NULL;
}

bool holiday_bolts_row_get(void)
{
    return ini_read_bool("holiday_bolts", "HolidayBolts", false);
}

bool holiday_bolts_row_set(bool enabled)
{
    return ini_write_int("holiday_bolts", "HolidayBolts", enabled ? 1 : 0);
}

bool holiday_bolts_row_available(void)
{
    return GetModuleHandleA("holiday_bolts.dll") != NULL;
}

bool jingle_bells_row_get(void)
{
    return ini_read_bool("jingle_bells", "Bells", false);
}

bool jingle_bells_row_set(bool enabled)
{
    return ini_write_int("jingle_bells", "Bells", enabled ? 1 : 0);
}

bool jingle_bells_row_available(void)
{
    return GetModuleHandleA("jingle_bells.dll") != NULL;
}

bool snowmen_row_get(void)
{
    return ini_read_bool("snowmen", "Snowmen", false);
}

bool snowmen_row_set(bool enabled)
{
    return ini_write_int("snowmen", "Snowmen", enabled ? 1 : 0);
}

bool snowmen_row_available(void)
{
    return GetModuleHandleA("snowmen.dll") != NULL;
}

/* Settling is left out on purpose: it makes the snow start thin and build up, so turning it on
 * with the rest would look as though the snow had not come on. */
static const festive_switch_t SWITCHES[] = {
    { snow_row_get, snow_row_set, snow_row_available },
    { snow_row_footprints_get, snow_row_footprints_set, snow_row_available },
    { hats_row_get, hats_row_set, hats_row_available },
    { snowballs_row_get, snowballs_row_set, snowballs_row_available },
    { candy_canes_row_get, candy_canes_row_set, candy_canes_row_available },
    { presents_row_get, presents_row_set, presents_row_available },
    { holiday_bolts_row_get, holiday_bolts_row_set, holiday_bolts_row_available },
    { jingle_bells_row_get, jingle_bells_row_set, jingle_bells_row_available },
    { snowmen_row_get, snowmen_row_set, snowmen_row_available },
    { sleighs_vehicles_get, sleighs_vehicles_set, sleighs_row_available },
    { sleighs_ride_get, sleighs_ride_set, sleighs_row_available }
};

const festive_switch_t *festive_switches(uint32_t *count)
{
    *count = (uint32_t)(sizeof SWITCHES / sizeof SWITCHES[0]);
    return SWITCHES;
}

bool festive_any_offered(const festive_switch_t *list, uint32_t count)
{
    uint32_t i;

    for (i = 0; i < count; ++i) {
        if (list[i].available()) {
            return true;
        }
    }
    return false;
}

bool festive_all_on(const festive_switch_t *list, uint32_t count)
{
    uint32_t i;

    for (i = 0; i < count; ++i) {
        if (list[i].available() && !list[i].get()) {
            return false;
        }
    }
    return festive_any_offered(list, count);
}

bool festive_press(const festive_switch_t *list, uint32_t count)
{
    bool     on = !festive_all_on(list, count);
    bool     written = true;
    uint32_t i;

    for (i = 0; i < count; ++i) {
        if (list[i].available() && list[i].get() != on && !list[i].set(on)) {
            written = false;
        }
    }
    return written;
}

void festive_all_label(char *out, size_t size)
{
    uint32_t                count = 0;
    const festive_switch_t *list = festive_switches(&count);

    (void)snprintf(out, size, "%s", festive_all_on(list, count) ? "Turn everything festive OFF"
                                                                 : "Turn everything festive ON");
}

bool festive_all_offered(void)
{
    uint32_t                count = 0;
    const festive_switch_t *list = festive_switches(&count);

    return festive_any_offered(list, count);
}

bool festive_all_run(void)
{
    uint32_t                count = 0;
    const festive_switch_t *list = festive_switches(&count);

    return count > 0u && festive_press(list, count);
}
