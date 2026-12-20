/* hats_row.c: see hats_row.h. */
#include "hats_row.h"

#include "common/ini.h"

#include <windows.h>

#define HATS_SECTION "santa_hats"
#define HATS_KEY     "Hats"
#define HATS_MODULE  "santa_hats.dll"

bool hats_row_get(void)
{
    /* Off when the key is absent, the same default santa_hats.dll reads, so the row and the DLL
     * never disagree about a file that predates the key. */
    return ini_read_bool(HATS_SECTION, HATS_KEY, false);
}

bool hats_row_set(bool enabled)
{
    return ini_write_int(HATS_SECTION, HATS_KEY, enabled ? 1 : 0);
}

bool hats_row_available(void)
{
    /* The loader puts every feature DLL in this one process, so a loaded module of that name is
     * the DLL itself. Asked each time the row is built: a handful of times a second while the
     * panel is open, never otherwise. */
    return GetModuleHandleA(HATS_MODULE) != NULL;
}
