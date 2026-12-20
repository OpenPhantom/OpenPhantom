/* snow_tuning_row.h: the four numbers of snow mode, as the Festive group's rows see them.
 *
 * How many flakes fall, how big they are drawn, how fast they fall and drift, and how white a
 * floor turns. Each reads and writes one [snow_mode] key and never calls snow_mode.dll, which
 * re-reads all four about once a second, so a drag shows on screen within that second. No other
 * row writes these keys.
 *
 * The ranges and the code defaults are the ones snow_mode.c clamps to and falls back on. A header
 * cannot be shared between two DLLs without one depending on the other, so the two are kept in
 * step by hand, and a number changed at one end has to change at the other.
 */
#ifndef DEV_OVERLAY_SNOW_TUNING_ROW_H
#define DEV_OVERLAY_SNOW_TUNING_ROW_H

#include <stdbool.h>
#include <stddef.h>

#define SNOW_FLAKES_LEAST       0.0f
#define SNOW_FLAKES_MOST        2000.0f
#define SNOW_FLAKES_STANDARD    700.0f

#define SNOW_FLAKE_SIZE_LEAST    0.5f
#define SNOW_FLAKE_SIZE_MOST     3.0f
#define SNOW_FLAKE_SIZE_STANDARD 1.0f

#define SNOW_FALL_SPEED_LEAST    0.25f
#define SNOW_FALL_SPEED_MOST     3.0f
#define SNOW_FALL_SPEED_STANDARD 1.0f

#define SNOW_FLOOR_COVER_LEAST    0.0f
#define SNOW_FLOOR_COVER_MOST     1.0f
#define SNOW_FLOOR_COVER_STANDARD 0.7f

/* `value` held to [least, most]. A value that is not a finite number comes back as `standard`,
 * where snow_mode.dll would put it, and never as either end. */
float snow_tuning_clamp(float value, float least, float most, float standard);

/* A typed number: digits with an optional decimal point, read the same on every Windows locale.
 * False, with `out` untouched, for empty text, a sign, any letter, or a trailing "x", which the
 * shared parser takes for the draw distance's own unit and these rows do not have. Not clamped. */
bool snow_tuning_parse(const char *text, float *out);

/* The flake count as a whole number, and the three scales with two decimals. Both always
 * terminate when `size` is at least one. */
void snow_tuning_format_count(float value, char *out, size_t size);
void snow_tuning_format_scale(float value, char *out, size_t size);

/* Each key as snow_mode.dll reads it, clamped, and each written clamped. The reads always have a
 * number to show; a write answers false when the file could not be written. */
bool snow_flakes_row_get(float *out);
bool snow_flakes_row_set(float value);
bool snow_flake_size_row_get(float *out);
bool snow_flake_size_row_set(float value);
bool snow_fall_speed_row_get(float *out);
bool snow_fall_speed_row_set(float value);
bool snow_floor_cover_row_get(float *out);
bool snow_floor_cover_row_set(float value);

/* Writes all four back to their standards through the setters above, the switches untouched.
 * False when any of the four writes did not land; the others are still attempted. */
bool snow_tuning_reset(void);

#endif /* DEV_OVERLAY_SNOW_TUNING_ROW_H */
