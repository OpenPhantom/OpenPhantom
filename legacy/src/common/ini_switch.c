/* ini_switch.c: see ini_switch.h. */
#include "common/ini_switch.h"

#include "common/ini.h"

#include <windows.h>

#define INTERVAL_MS 1000u

bool ini_switch_poll(ini_switch_t *to)
{
    uint64_t now = GetTickCount64();
    bool     on;
    bool     changed;

    if (to->read && now - to->last < INTERVAL_MS) {
        return false;
    }
    to->read = true;
    to->last = now;
    on       = ini_read_bool(to->section, to->key, false);
    changed  = on != to->on;
    to->on   = on;
    return changed;
}
