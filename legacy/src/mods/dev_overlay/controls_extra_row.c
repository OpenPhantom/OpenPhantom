/* controls_extra_row.c: see controls_extra_row.h. */
#include "controls_extra_row.h"

#include "common/ini.h"

/* The defaults are the shipped ones of the DLL that reads each key, and the two stay in step. */

bool turn_faster_row_get(void)
{
    return ini_read_bool("enhanced_input", "TurnFasterRunning", false);
}

bool turn_faster_row_set(bool enabled)
{
    return ini_write_int("enhanced_input", "TurnFasterRunning", enabled ? 1 : 0);
}

bool rumble_row_get(void)
{
    return ini_read_bool("controller_input", "Rumble", false);
}

bool rumble_row_set(bool enabled)
{
    return ini_write_int("controller_input", "Rumble", enabled ? 1 : 0);
}
