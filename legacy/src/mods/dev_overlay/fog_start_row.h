/* fog_start_row.h: where the fog begins, as the panel's own row: [view_distance_fix] FogStart.
 *
 * The thickness row moves the whole band. This one leaves the band's end where it is and moves its
 * beginning: 0 has the fog begin at the eye, 1 where the level has it, and 2 only just before
 * everything is gone. view_distance_fix.dll reads the key once a second.
 */
#ifndef DEV_OVERLAY_FOG_START_ROW_H
#define DEV_OVERLAY_FOG_START_ROW_H

#include <stdbool.h>

#define FOG_START_MIN     0.0f
#define FOG_START_MAX     2.0f
#define FOG_START_DEFAULT 1.0f

/* Always a number: an absent key, or one that is not a number, is the level's own. */
bool fog_start_row_get(float *out);
bool fog_start_row_set(float value);
bool fog_start_row_standard(float *out);

#endif /* DEV_OVERLAY_FOG_START_ROW_H */
