/* ini_switch.h: one on or off key of the settings file, read again about once a second.
 *
 * For a DLL whose feature a player turns on and off while the game runs. It asks every frame or on
 * every call of its hooks; the file is only looked at when a second has gone by.
 */
#ifndef COMMON_INI_SWITCH_H
#define COMMON_INI_SWITCH_H

#include <stdbool.h>
#include <stdint.h>

typedef struct ini_switch {
    const char *section;
    const char *key;
    bool        on;          /* as last read; off until then, and off when the key is absent */
    bool        read;
    uint64_t    last;
} ini_switch_t;

/* Reads the key when the last look is a second old or there was none. True when it changed, and
 * for a first look that finds it on. */
bool ini_switch_poll(ini_switch_t *to);

#endif /* COMMON_INI_SWITCH_H */
