/* snowballs_row.h: the developer menu's switch for snowball grenades, a row under the Festive
 * heading (overlay_festive.c).
 *
 * Reads and writes [snowballs] Snowballs. Like the other rows that belong to another DLL it edits
 * the settings file and never calls the DLL, so it works with snowballs.dll deleted and the
 * setting survives a restart. snowballs.dll re-reads the key about once a second. It does not
 * depend on the snow or the hats.
 *
 * Offered only while snowballs.dll is loaded, so a player without it sees why the switch does
 * nothing instead of flipping a key no one reads.
 */
#ifndef DEV_OVERLAY_SNOWBALLS_ROW_H
#define DEV_OVERLAY_SNOWBALLS_ROW_H

#include <stdbool.h>

bool snowballs_row_get(void);
bool snowballs_row_set(bool enabled);

/* Whether snowballs.dll is loaded in this process. */
bool snowballs_row_available(void);

#endif /* DEV_OVERLAY_SNOWBALLS_ROW_H */
