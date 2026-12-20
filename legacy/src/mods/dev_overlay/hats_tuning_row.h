/* hats_tuning_row.h: the four numbers of the Santa hats, as the Festive group's rows see them.
 *
 * The hat's size, how far its tube folds over, how far the tip hangs on past the fold, and the
 * bobble's size. Each reads and writes one [santa_hats] key and never calls santa_hats.dll, which
 * re-reads all four about once a second and builds every hat again when one changes, so a drag
 * shows on screen within that second. No other row writes these keys.
 *
 * The ranges and the code defaults are the ones santa_hats/hat_spine.h clamps to and falls back
 * on. A header cannot be shared between two DLLs without one depending on the other, so the two
 * are kept in step by hand, and a number changed at one end has to change at the other.
 */
#ifndef DEV_OVERLAY_HATS_TUNING_ROW_H
#define DEV_OVERLAY_HATS_TUNING_ROW_H

#include <stdbool.h>

#define HATS_SIZE_LEAST      0.5f
#define HATS_SIZE_MOST       2.0f
#define HATS_SIZE_STANDARD   1.0f

#define HATS_FOLD_LEAST      0.0f
#define HATS_FOLD_MOST       180.0f
#define HATS_FOLD_STANDARD   140.0f

#define HATS_FLOP_LEAST      0.0f
#define HATS_FLOP_MOST       1.0f
#define HATS_FLOP_STANDARD   0.5f

#define HATS_BOBBLE_LEAST    0.1f
#define HATS_BOBBLE_MOST     0.6f
#define HATS_BOBBLE_STANDARD 0.28f

/* Each key as santa_hats.dll reads it, clamped, and each written clamped; a value that is not a
 * finite number is written as the standard. The fold is written in whole degrees, the others with
 * two decimals. The reads always have a number to show; a write answers false when the file
 * could not be written. */
bool hats_size_row_get(float *out);
bool hats_size_row_set(float value);
bool hats_fold_row_get(float *out);
bool hats_fold_row_set(float value);
bool hats_flop_row_get(float *out);
bool hats_flop_row_set(float value);
bool hats_bobble_row_get(float *out);
bool hats_bobble_row_set(float value);

/* Writes all four back to their standards through the setters above, the switch untouched.
 * False when any of the four writes did not land; the others are still attempted. */
bool hats_tuning_reset(void);

#endif /* DEV_OVERLAY_HATS_TUNING_ROW_H */
