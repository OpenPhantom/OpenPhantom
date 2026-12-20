/* hats_row.h: the developer menu's switch for Santa hats, a row under the Festive heading
 * (overlay_festive.c).
 *
 * Reads and writes [santa_hats] Hats. Like the other rows that belong to another DLL it edits the
 * settings file and never calls the DLL, so it works with santa_hats.dll deleted and the setting
 * survives a restart. santa_hats.dll re-reads the key about once a second. The hats do not depend
 * on the snow: either can be on alone.
 *
 * Offered only while santa_hats.dll is loaded, so a player without it sees why the switch does
 * nothing instead of flipping a key no one reads.
 */
#ifndef DEV_OVERLAY_HATS_ROW_H
#define DEV_OVERLAY_HATS_ROW_H

#include <stdbool.h>

bool hats_row_get(void);
bool hats_row_set(bool enabled);

/* Whether santa_hats.dll is loaded in this process. */
bool hats_row_available(void);

#endif /* DEV_OVERLAY_HATS_ROW_H */
