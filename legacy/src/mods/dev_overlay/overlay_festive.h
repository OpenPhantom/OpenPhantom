/* overlay_festive.h: the panel's OpenPhantom group for seasonal things, under the heading Festive.
 *
 * One button at the top turns every feature on or off and leaves `Snow settles` as it is
 * (festive_switches.h).
 *
 * Then snow: the switch of snow_mode.dll and, directly under it, its four numbers with a track
 * each, so the snow can be tuned while it falls, then the footprints and settling switches. Then
 * the switch of santa_hats.dll, which works with the snow on or off, with the hat's four numbers
 * and their reset under it. Then the switch of snowballs.dll and its three note lines. Then
 * the switch of candy_canes.dll with the cane's look under it. Then the four that are one switch
 * each, presents.dll, holiday_bolts.dll, jingle_bells.dll and snowmen.dll. Last the two switches of
 * santa_sleighs.dll, how fast the sleigh to fly goes and which way its stick works. The rows write keys in
 * the section of each DLL and never call one; each re-reads its own about once a second. All are
 * each player's own picture and sound, so a session holds none of the group.
 */
#ifndef DEV_OVERLAY_OVERLAY_FESTIVE_H
#define DEV_OVERLAY_OVERLAY_FESTIVE_H

#include "overlay_model.h"
#include "overlay_number.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The button and a divider; the snow's switch, four numbers of two rows each (the value and its
 * track), the reset, the footprints switch with its two note lines, settling; a divider, the hats'
 * switch, its four numbers of two rows each and its reset; a divider, the snowballs' switch and its
 * three note lines; a divider, the candy canes' switch, two switches of its look, two numbers of
 * two rows each, the reset and two note lines; a divider, the four switches and their two note
 * lines; a divider, the sleighs' two switches, a number of two rows, a switch and six note
 * lines. */
#define OVERLAY_FESTIVE_ROW_COUNT 62u

/* What the group's table draws, so the constant above can be checked against it instead of
 * believed. */
uint32_t overlay_festive_row_count(void);

/* Fills everything about one row except `group` and `id`, which belong to the caller's
 * numbering. `editing_text` is what has been typed so far when a number is being typed into,
 * or NULL. */
void overlay_festive_row(uint32_t slot, const char *editing_text, overlay_row_t *out);

/* Flips a switch. False when the slot is not one, the row is unavailable, or the write
 * failed. */
bool overlay_festive_toggle(uint32_t slot);

/* Commits typed text to a number. False when the slot is no number row or the text is not a
 * number, which leaves the setting alone instead of writing a zero. */
bool overlay_festive_commit(uint32_t slot, const char *text);

/* Drags a track to `fraction`, 0 to 1, on the row's own step. False for any other slot or a
 * failed write. */
bool overlay_festive_slider_set(uint32_t slot, float fraction);

/* What the row above that track reads with the handle at `fraction`; see overlay_kit.h. */
bool overlay_festive_slider_value(uint32_t slot, float fraction, char *out, size_t size);

/* The numbers behind that track: its ends, the two press sizes and the standard. False for a
 * slot that is no track. */
bool overlay_festive_slider_limits(uint32_t slot, overlay_number_t *out);

#endif /* DEV_OVERLAY_OVERLAY_FESTIVE_H */
