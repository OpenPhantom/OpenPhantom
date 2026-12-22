/* pad_tuning_row.h: the three numbers of the controller, as the Controls group's rows see them.
 *
 * How far each stick has to move before it counts, and how hard the pad rumbles. The left stick
 * walks and belongs to enhanced_input.dll; the right one looks around and belongs to
 * controller_input.dll, which has the rumble too. Each DLL reads its keys again about once a
 * second, so a drag is felt within that second.
 *
 * The ranges and the code defaults are the ones those two DLLs hold their keys to. Two DLLs cannot
 * share a header without one depending on the other, so the ends are kept in step by hand.
 */
#ifndef DEV_OVERLAY_PAD_TUNING_ROW_H
#define DEV_OVERLAY_PAD_TUNING_ROW_H

#include <stdbool.h>

#define PAD_DEADZONE_LEAST      0.0f
#define PAD_DEADZONE_MOST       0.9f
#define PAD_DEADZONE_STANDARD   0.24f

#define PAD_RUMBLE_LEAST        0.0f
#define PAD_RUMBLE_MOST         1.0f
#define PAD_RUMBLE_STANDARD     1.0f

/* Each key held to its range, read and written, with two decimals in the file. A value that is not
 * a finite number becomes the standard. A write answers false when the file could not be
 * written. */
float walk_deadzone_row_get(void);
bool  walk_deadzone_row_set(float value);
float look_deadzone_row_get(void);
bool  look_deadzone_row_set(float value);
float rumble_strength_row_get(void);
bool  rumble_strength_row_set(float value);

#endif /* DEV_OVERLAY_PAD_TUNING_ROW_H */
