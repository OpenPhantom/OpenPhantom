/* overlay_modelswap.c: see overlay_modelswap.h. */
#include "overlay_modelswap.h"

#include "character_model.h"
#include "character_model_roster.h"
#include "overlay_row_fill.h"

/* The heading over the cut characters is a row of the group and not of the roster, so every row
 * under it is one past its body's id. This is where it stands, or -1 with nothing to stand over. */
static int32_t heading_slot(void)
{
    uint32_t first = character_model_roster_cut_first();

    return first < character_model_count() ? (int32_t)first : -1;
}

/* The body a row is for. Never asked of the heading's own slot. */
static uint32_t id_of(uint32_t slot)
{
    int32_t heading = heading_slot();

    return heading >= 0 && slot > (uint32_t)heading ? slot - 1u : slot;
}

uint32_t overlay_modelswap_row_count(void)
{
    uint32_t count = character_model_count() + (heading_slot() >= 0 ? 1u : 0u);

    return count > OVERLAY_MODELSWAP_ROWS_MAX ? OVERLAY_MODELSWAP_ROWS_MAX : count;
}

void overlay_modelswap_row(uint32_t slot, overlay_row_t *out)
{
    const uint32_t id = id_of(slot);
    const char    *name;

    if (out == NULL) {
        return;
    }
    overlay_row_defaults(out);
    if ((int32_t)slot == heading_slot()) {
        out->kind = OVERLAY_ROW_INFO;
        overlay_row_label(out->label, "  Cut characters");
        out->available = false;   /* a heading, never clicked */
        return;
    }
    name = character_model_name(id);
    if (name == NULL) {
        overlay_row_label(out->label, "");   /* past the end; a blank shows the caller's bug */
        out->available = false;
        return;
    }
    overlay_row_label(out->label, name);
    /* One entry of a list: the player wears one of these and the mark says which. It was a switch
     * per model, so a roster of twenty read as twenty things that could be on at once.
     *
     * Asked of the engine on every repaint rather than remembered: a level change builds a fresh
     * body in the player's own model, and nothing tells this file that it happened. */
    out->kind      = OVERLAY_ROW_CHOICE;
    out->on        = character_model_is_current(id);
    out->available = character_model_is_available(id);
}

bool overlay_modelswap_toggle(uint32_t slot)
{
    /* It takes effect under the click: nothing about it needs the engine's permission the way a
     * respawn does, it rebinds the body that is already standing there. */
    return (int32_t)slot != heading_slot() && character_model_select(id_of(slot));
}
