/* snow_row.h: the developer menu's switches for snow mode, rows under the Festive heading
 * (overlay_festive.c).
 *
 * Reads and writes [snow_mode] Snow, Footprints and Settle. Like the other rows that belong to
 * another DLL they edit the settings file and never call the DLL, so they work with snow_mode.dll
 * deleted and the settings survive a restart. snow_mode.dll re-reads the keys about once a second.
 *
 * Offered only while snow_mode.dll is loaded, so a player without it sees why a switch does
 * nothing instead of flipping a key no one reads.
 */
#ifndef DEV_OVERLAY_SNOW_ROW_H
#define DEV_OVERLAY_SNOW_ROW_H

#include <stdbool.h>

bool snow_row_get(void);
bool snow_row_set(bool enabled);

/* The two switches that ride on the snow, [snow_mode] Footprints and Settle, off when absent
 * as snow_mode.dll reads them. No other row writes either key. */
bool snow_row_footprints_get(void);
bool snow_row_footprints_set(bool enabled);
bool snow_row_settle_get(void);
bool snow_row_settle_set(bool enabled);

/* Whether snow_mode.dll is loaded in this process. */
bool snow_row_available(void);

#endif /* DEV_OVERLAY_SNOW_ROW_H */
