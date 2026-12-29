/* controls_extra_row.h: two switches of the Controls group, faster turning while running and the
 * controller's rumble.
 *
 * Each is one key of engine_fixes.ini, read again about once a second by the DLL that owns it, so a
 * press is in force within the second. Both are off until a player turns them on.
 */
#ifndef DEV_OVERLAY_CONTROLS_EXTRA_ROW_H
#define DEV_OVERLAY_CONTROLS_EXTRA_ROW_H

#include <stdbool.h>

bool turn_faster_row_get(void);
bool turn_faster_row_set(bool enabled);

bool rumble_row_get(void);
bool rumble_row_set(bool enabled);

#endif /* DEV_OVERLAY_CONTROLS_EXTRA_ROW_H */
