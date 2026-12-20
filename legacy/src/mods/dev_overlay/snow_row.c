/* snow_row.c: see snow_row.h. */
#include "snow_row.h"

#include "common/ini.h"

#include <windows.h>

#define SNOW_SECTION "snow_mode"
#define SNOW_KEY     "Snow"
#define SNOW_MODULE  "snow_mode.dll"

bool snow_row_get(void)
{
    /* Off when the key is absent, the same default snow_mode.dll reads, so the row and the DLL
     * never disagree about a file that predates the key. */
    return ini_read_bool(SNOW_SECTION, SNOW_KEY, false);
}

bool snow_row_set(bool enabled)
{
    return ini_write_int(SNOW_SECTION, SNOW_KEY, enabled ? 1 : 0);
}

bool snow_row_footprints_get(void)
{
    return ini_read_bool(SNOW_SECTION, "Footprints", false);
}

bool snow_row_footprints_set(bool enabled)
{
    return ini_write_int(SNOW_SECTION, "Footprints", enabled ? 1 : 0);
}

bool snow_row_settle_get(void)
{
    return ini_read_bool(SNOW_SECTION, "Settle", false);
}

bool snow_row_settle_set(bool enabled)
{
    return ini_write_int(SNOW_SECTION, "Settle", enabled ? 1 : 0);
}

bool snow_row_available(void)
{
    /* The loader puts every feature DLL in this one process, so a loaded module of that name is
     * the DLL itself. Asked each time the row is built, which is a handful of times a second while
     * the panel is open and never otherwise. */
    return GetModuleHandleA(SNOW_MODULE) != NULL;
}
