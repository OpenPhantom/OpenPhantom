/* candy_canes_row.h: the candy cane lightsabers, as the Festive group's rows see them.
 *
 * The switch, the straight end, the blade's own colour, and two numbers: how many stripes and how
 * thick the stick is. Each reads and writes one [candy_canes] key and never calls
 * candy_canes.dll, which re-reads all five about once a second. No other row writes these keys.
 *
 * The ranges and the code defaults are the ones candy_canes.c clamps to and falls back on. A header
 * cannot be shared between two DLLs without one depending on the other, so the two are kept in
 * step by hand, and a number changed at one end has to change at the other.
 */
#ifndef DEV_OVERLAY_CANDY_CANES_ROW_H
#define DEV_OVERLAY_CANDY_CANES_ROW_H

#include <stdbool.h>

#define CANES_STRAIGHT_STANDARD   false
#define CANES_OWN_STANDARD        false

#define CANES_STRIPES_LEAST       4.0f
#define CANES_STRIPES_MOST        14.0f
#define CANES_STRIPES_STANDARD    8.0f

#define CANES_THICKNESS_LEAST     0.5f
#define CANES_THICKNESS_MOST      2.0f
#define CANES_THICKNESS_STANDARD  1.0f

bool candy_canes_row_get(void);
bool candy_canes_row_set(bool enabled);

/* Both are off by default, so a folded Festive heading counts neither as something switched on. */
bool candy_canes_straight_get(void);
bool candy_canes_straight_set(bool straight);
bool candy_canes_own_get(void);
bool candy_canes_own_set(bool own);

/* Both numbers are read and written clamped; a value that is not a finite number is written as the
 * standard. The stripes are written whole, the thickness with two decimals. */
bool candy_canes_stripes_get(float *out);
bool candy_canes_stripes_set(float value);
bool candy_canes_thickness_get(float *out);
bool candy_canes_thickness_set(float value);

/* Writes the look's four keys back to their standards, the switch untouched. False when any write
 * did not land; the others are still attempted. */
bool candy_canes_reset(void);

/* Whether candy_canes.dll is loaded in this process. */
bool candy_canes_row_available(void);

#endif /* DEV_OVERLAY_CANDY_CANES_ROW_H */
