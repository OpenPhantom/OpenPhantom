/* overlay_controls.h: the panel's OpenPhantom group for the control scheme, "Enhanced input".
 *
 * A group of its own for the reason Window mode and Frame rate became one: these rows answer
 * one question a player arrives with, how to play this on a pad or a mouse, and among two dozen
 * settings in Utilities they read as unrelated switches with the game's own names on them.
 * Together under one heading, with the one-click switch at the top, they read as the scheme they
 * are.
 *
 * The rows write the settings file and none calls the DLL that reads it, so the group works with
 * that DLL deleted and a choice takes effect on its next once-a-second read. The controller layout
 * and the two buttons are different: the pad's buttons belong to the game, so those write the
 * game's own obi.ini and have the game read it again. The rows themselves live in their own files;
 * this file is only the order they are drawn in and the ways one is acted on.
 */
#ifndef DEV_OVERLAY_OVERLAY_CONTROLS_H
#define DEV_OVERLAY_OVERLAY_CONTROLS_H

#include "overlay_model.h"
#include "overlay_number.h"

#include <stdbool.h>
#include <stdint.h>

/* The one-click switch, free look, strafe, the two built on free look, the key and the
 * pad button that bring the game's own movement back while held, the PlayStation controller
 * layout with a line under it saying when it takes effect, the mouse speed with its slider, faster
 * turning and the rumble, the rumble's strength and the two dead zones, each with its slider, the
 * two buttons that save and load the player's controls with a line under
 * them, and a fold that says what each of them does, last so that its lines are the last rows of
 * the group and a slot stays its id whether or not it is open. */
#define OVERLAY_CONTROLS_FIXED_ROWS  23u
#define OVERLAY_CONTROLS_SUMMARY_SLOT 22u

/* Each row of the scheme gets a line and one or two continuations, since what a row does is a
 * sentence wider than the panel, the mouse speed gets one line, and the two dead zones share two as
 * the two buttons do. */
#define OVERLAY_CONTROLS_LINE_COUNT 27u
#define OVERLAY_CONTROLS_ROWS_MAX   (OVERLAY_CONTROLS_FIXED_ROWS + OVERLAY_CONTROLS_LINE_COUNT)

/* How many rows the group draws right now: the fixed ones, or those and the lines. */
uint32_t overlay_controls_row_count(void);

/* Folds the lines, so the panel opens the way the groups do: folded. */
void overlay_controls_reset(void);

/* Fills everything about one row except `group` and `id`, which belong to the caller's numbering.
 * `editing_text` is what has been typed so far when this row is the one being typed into, and
 * NULL otherwise; `capturing` is whether this row waits for the key it is to be bound to. */
void overlay_controls_row(uint32_t slot, const char *editing_text, bool capturing,
                          overlay_row_t *out);

/* Binds the group's one key row. False for any other slot and for a key it refuses. */
bool overlay_controls_bind(uint32_t slot, int32_t virtual_key);

/* Flips a switch, steps the hold's pad button to the next, or opens and shuts the fold. False
 * when the slot is neither, the row is unavailable, or the file could not be written, and in
 * every one of those the caller leaves the row where it was. */
bool overlay_controls_toggle(uint32_t slot);

/* Commits typed text to a number. False when the slot is not one or the text is not a number,
 * which leaves the setting alone instead of writing a zero. */
bool overlay_controls_commit(uint32_t slot, const char *text);

/* Drags a number's slider to `fraction`, 0 to 1. False for any other slot or a failed write.
 * Never at the full rate: the effect is felt on the next move of the mouse or the stick, not seen
 * under the hand the way the field of view is. */
bool overlay_controls_slider_set(uint32_t slot, float fraction);

/* What the row above that track reads with the handle at `fraction`; see overlay_kit.h. */
bool overlay_controls_slider_value(uint32_t slot, float fraction, char *out, size_t size);

/* The numbers behind that track: its two ends, the two press sizes and the standard. The
 * group holds no table, so it states them here in the same shape overlay_kit_limits()
 * answers in, and the sideways keys and Default reach this row through the same arithmetic
 * as every row that is in one. False for any other slot. */
bool overlay_controls_slider_limits(uint32_t slot, overlay_number_t *out);

#endif /* DEV_OVERLAY_OVERLAY_CONTROLS_H */
