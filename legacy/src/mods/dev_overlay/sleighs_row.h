/* sleighs_row.h: Santa's sleighs, as the Festive group's rows see them.
 *
 * Three switches, the vehicles, the one to fly and which way its stick lifts the nose, and one
 * number, how fast that one goes in times a run. Each reads and writes one [santa_sleighs] key and
 * never calls santa_sleighs.dll, which re-reads them about once a second. The range and the defaults
 * are the ones sleigh_ride.c and sleigh_pilot.c clamp to and fall back on, kept in step by hand.
 */
#ifndef DEV_OVERLAY_SLEIGHS_ROW_H
#define DEV_OVERLAY_SLEIGHS_ROW_H

#include <stdbool.h>
#include <stddef.h>

#define SLEIGH_SPEED_LEAST     1.0f
#define SLEIGH_SPEED_MOST      3.0f
#define SLEIGH_SPEED_STANDARD  2.0f
#define SLEIGH_KEY_STANDARD    66          /* B, a virtual key code */
#define SLEIGH_BUTTON_STANDARD "Y"

bool sleighs_vehicles_get(void);
bool sleighs_vehicles_set(bool enabled);
bool sleighs_ride_get(void);
bool sleighs_ride_set(bool enabled);

/* Whether pushing the stick away lifts the nose. Off it drops it, as in an aeroplane. */
bool sleighs_flip_get(void);
bool sleighs_flip_set(bool enabled);

/* The ride switch's label, with the key and the button that get the player in and out. */
void sleighs_ride_label(char *out, size_t size);

/* Read and written clamped, with two decimals; a value that is no number is written as the
 * standard. */
bool sleighs_speed_get(float *out);
bool sleighs_speed_set(float value);

/* Whether santa_sleighs.dll is loaded in this process. */
bool sleighs_row_available(void);

#endif /* DEV_OVERLAY_SLEIGHS_ROW_H */
