/* snowballs_row.c: see snowballs_row.h. */
#include "snowballs_row.h"

#include "common/ini.h"

#include <windows.h>

#define SNOWBALLS_SECTION "snowballs"
#define SNOWBALLS_KEY     "Snowballs"
#define SNOWBALLS_MODULE  "snowballs.dll"

bool snowballs_row_get(void)
{
    /* Off when the key is absent, the same default snowballs.dll reads, so the row and the DLL
     * never disagree about a file that predates the key. */
    return ini_read_bool(SNOWBALLS_SECTION, SNOWBALLS_KEY, false);
}

bool snowballs_row_set(bool enabled)
{
    return ini_write_int(SNOWBALLS_SECTION, SNOWBALLS_KEY, enabled ? 1 : 0);
}

bool snowballs_row_available(void)
{
    /* Asked each time the row is built, a handful of times a second while the panel is open. */
    return GetModuleHandleA(SNOWBALLS_MODULE) != NULL;
}
