/* overlay_cut.h: the panel's OpenPhantom group for the characters and models the game ships and
 * never shows (cut_content.h), under the heading Cut content.
 *
 * It brings the two things the panel can do with a body together for these files alone: spawn one,
 * and look like one. Nothing here spawns or swaps anything itself. A pick sets the entity spawner's
 * own choice, the placement is the spawner's own mode, and a body is put on through the model
 * swap, so a cut character behaves in every way as one from the other two groups does. Both of
 * those list the cut files as well, under headings of their own.
 *
 * Five rows with the lists shut: the cut character to spawn, the cut model to spawn, the
 * placement, a note, and the character to look like. A list opens under its row and a pick closes
 * it. While the spawner cannot be used a row under the note says why.
 */
#ifndef DEV_OVERLAY_OVERLAY_CUT_H
#define DEV_OVERLAY_OVERLAY_CUT_H

#include "cut_content.h"
#include "overlay_model.h"

#include <stdbool.h>
#include <stdint.h>

/* The slots with the lists shut and the spawner usable. */
#define OVERLAY_CUT_CHARACTER_SLOT 0u
#define OVERLAY_CUT_MODEL_SLOT     1u
#define OVERLAY_CUT_PLACE_SLOT     2u
#define OVERLAY_CUT_NOTE_SLOT      3u
#define OVERLAY_CUT_LOOK_SLOT      4u
#define OVERLAY_CUT_FIXED_ROWS     5u
/* Every row at once: those, the reason, and both kinds of list open. */
#define OVERLAY_CUT_ROWS_MAX \
    (OVERLAY_CUT_FIXED_ROWS + 1u + CUT_CONTENT_ROWS + CUT_CONTENT_WEARABLE)

uint32_t overlay_cut_row_count(void);

/* Closes the lists, so the panel opens the way the groups do: folded. */
void overlay_cut_reset(void);

/* Fills everything about one row except `group` and `id`, which belong to the caller's
 * numbering. */
void overlay_cut_row(uint32_t slot, overlay_row_t *out);

/* Opens and closes a list, picks an entry, or asks for the placement mode. False for a slot that is
 * nothing, or a refusal. */
bool overlay_cut_toggle(uint32_t slot);

#endif /* DEV_OVERLAY_OVERLAY_CUT_H */
