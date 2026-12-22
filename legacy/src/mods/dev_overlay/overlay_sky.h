/* overlay_sky.h: the panel's OpenPhantom group for the sky drawn behind a level, under the heading
 * Sky.
 *
 * The list first, one entry per sky, always shown, the way the window's shapes are: the level's
 * own and the eight styles editor_b3d_compatibility.dll makes. Shown whole rather than behind a
 * row that opens, so a folded heading names the sky in force (a band word comes only from a
 * chosen entry on screen). Then the variation and the reach, each a number with its track, and two
 * note lines.
 *
 * The rows write [editor_b3d_compatibility] and never call that DLL (sky_style_row.h). The sky is
 * this machine's own picture, so a session takes none of the group.
 */
#ifndef DEV_OVERLAY_OVERLAY_SKY_H
#define DEV_OVERLAY_OVERLAY_SKY_H

#include "overlay_model.h"
#include "overlay_number.h"
#include "sky_style_row.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The list's entries are slots 0 to SKY_STYLE_COUNT, each slot its Sky value. */
#define OVERLAY_SKY_ENTRY_FIRST     0u
#define OVERLAY_SKY_VARIATION_SLOT  ((uint32_t)SKY_STYLE_ENTRIES)
#define OVERLAY_SKY_TRACK_SLOT      (OVERLAY_SKY_VARIATION_SLOT + 1u)
#define OVERLAY_SKY_REACH_SLOT      (OVERLAY_SKY_TRACK_SLOT + 1u)
#define OVERLAY_SKY_REACH_TRACK     (OVERLAY_SKY_REACH_SLOT + 1u)
#define OVERLAY_SKY_PER_LEVEL_SLOT  (OVERLAY_SKY_REACH_TRACK + 1u)
#define OVERLAY_SKY_NOTE_SLOT       (OVERLAY_SKY_PER_LEVEL_SLOT + 1u)
/* The entries, the variation and the reach with their tracks, the button that says whether
 * the sky is every level's, and two note lines. */
#define OVERLAY_SKY_ROW_COUNT       (OVERLAY_SKY_NOTE_SLOT + 2u)

/* What the group draws, so the constant above can be checked against it instead of believed. */
uint32_t overlay_sky_row_count(void);

/* Fills everything about one row except `group` and `id`, which belong to the caller's
 * numbering. `editing_text` is what has been typed so far when the variation is being typed
 * into, or NULL. */
void overlay_sky_row(uint32_t slot, const char *editing_text, overlay_row_t *out);

/* Picks an entry of the list. False for any other slot, an unoffered row or a failed write. */
bool overlay_sky_toggle(uint32_t slot);

/* Commits typed text to the variation or the reach. False when the slot is neither or the text is
 * not a number, which leaves the setting alone instead of writing a zero. */
bool overlay_sky_commit(uint32_t slot, const char *text);

/* The two tracks: dragged to a fraction, read at one, and their own numbers. False for any other
 * slot. */
bool overlay_sky_slider_set(uint32_t slot, float fraction);
bool overlay_sky_slider_value(uint32_t slot, float fraction, char *out, size_t size);
bool overlay_sky_slider_limits(uint32_t slot, overlay_number_t *out);

#endif /* DEV_OVERLAY_OVERLAY_SKY_H */
