/* overlay_cut.c: see overlay_cut.h. */
#include "overlay_cut.h"

#include "character_model.h"
#include "character_model_roster.h"
#include "entity_names.h"
#include "entity_offer.h"
#include "npc_spawner.h"
#include "overlay_reason.h"
#include "overlay_row_fill.h"
#include "overlay_spawn.h"
#include "spawn_place.h"

#include "common/text.h"

#include <stddef.h>
#include <stdint.h>

/* The two lists of files to spawn. One shape and two of it, by the shelf each reads. */
typedef struct cut_list {
    const entity_section_t section;
    const char *const      label;
    bool                   open;
    uint32_t               kind[CUT_CONTENT_ROWS];   /* the spawner's own index of each entry */
    uint32_t               count;                    /* 0 while the list is shut */
} cut_list_t;

static cut_list_t lists[] = {
    { ENTITY_SECTION_CUT_FIGURES, "Cut character to spawn", false, { 0u }, 0u },
    { ENTITY_SECTION_CUT_MODELS,  "Cut model to spawn",     false, { 0u }, 0u }
};
#define LISTS (sizeof lists / sizeof lists[0])

static bool        look_open;
static const char *why_not;     /* why the spawner cannot be used, or NULL; read once a rebuild */

typedef enum cut_what {
    CUT_ROW_LIST, CUT_ROW_ENTRY, CUT_ROW_PLACE, CUT_ROW_NOTE, CUT_ROW_WHY, CUT_ROW_LOOK,
    CUT_ROW_BODY, CUT_ROW_NOTHING
} cut_what_t;

static void build_list(cut_list_t *list)
{
    uint32_t           kinds = npc_spawner_kind_count();
    uint32_t           k;
    npc_spawner_kind_t kind;

    list->count = 0;
    if (!list->open) {
        return;
    }
    for (k = 0; k < kinds && list->count < CUT_CONTENT_ROWS; ++k) {
        if (npc_spawner_kind(k, &kind) && kind.section == (uint8_t)list->section) {
            list->kind[list->count++] = k;
        }
    }
}

static uint32_t look_rows(void)
{
    return look_open ? character_model_count() - character_model_roster_cut_first() : 0u;
}

/* What a drawn slot is. `at` is the list for a list's row and for its entries, `index` the entry. */
static cut_what_t what_is(uint32_t slot, uint32_t *at, uint32_t *index)
{
    uint32_t i;

    *at    = 0;
    *index = 0;
    for (i = 0; i < LISTS; ++i) {
        *at = i;
        if (slot == 0u) {
            return CUT_ROW_LIST;
        }
        slot -= 1u;
        if (slot < lists[i].count) {
            *index = slot;
            return CUT_ROW_ENTRY;
        }
        slot -= lists[i].count;
    }
    if (slot == 0u) {
        return CUT_ROW_PLACE;
    }
    if (slot == 1u) {
        return CUT_ROW_NOTE;
    }
    slot -= 2u;
    if (why_not != NULL) {
        if (slot == 0u) {
            return CUT_ROW_WHY;
        }
        slot -= 1u;
    }
    if (slot == 0u) {
        return CUT_ROW_LOOK;
    }
    slot -= 1u;
    if (slot < look_rows()) {
        *index = slot;
        return CUT_ROW_BODY;
    }
    return CUT_ROW_NOTHING;
}

uint32_t overlay_cut_row_count(void)
{
    uint32_t rows = OVERLAY_CUT_FIXED_ROWS + look_rows();
    uint32_t i;

    why_not = overlay_spawn_why_not();
    for (i = 0; i < LISTS; ++i) {
        build_list(&lists[i]);
        rows += lists[i].count;
    }
    return rows + (why_not != NULL ? 1u : 0u);
}

void overlay_cut_reset(void)
{
    uint32_t i;

    for (i = 0; i < LISTS; ++i) {
        lists[i].open = false;
    }
    look_open = false;
}

/* The spawner's chosen kind when it stands on `section`, or false: this group names nothing that was
 * picked in the spawner's own list from another shelf, and places nothing of that kind either. */
static bool chosen_on(entity_section_t section, npc_spawner_kind_t *out)
{
    int32_t chosen = npc_spawner_chosen();

    return chosen >= 0 && npc_spawner_kind((uint32_t)chosen, out) &&
           out->section == (uint8_t)section;
}

static bool chosen_here(npc_spawner_kind_t *out)
{
    uint32_t i;

    for (i = 0; i < LISTS; ++i) {
        if (chosen_on(lists[i].section, out)) {
            return true;
        }
    }
    return false;
}

static void name_the_choice(bool chosen, const npc_spawner_kind_t *kind, overlay_row_t *out)
{
    if (chosen) {
        overlay_spawn_kind_words(kind, false, out->value, sizeof out->value);
    } else {
        text_format(out->value, sizeof out->value, "None");
    }
}

static void entry_row(uint32_t kind_index, overlay_row_t *out)
{
    npc_spawner_kind_t kind;
    char               words[OVERLAY_LABEL_MAX];
    char               line[OVERLAY_LABEL_MAX];

    out->kind = OVERLAY_ROW_CHOICE;
    if (!npc_spawner_kind(kind_index, &kind)) {
        overlay_row_label(out->label, "");
        out->available = false;
        return;
    }
    overlay_spawn_kind_words(&kind, true, words, sizeof words);
    text_format(line, sizeof line, "    %s", words);
    overlay_row_label(out->label, line);
    out->available = why_not == NULL;
    out->on        = npc_spawner_chosen() == (int32_t)kind_index;
}

/* The cut body the player has on, as the name on the row's chip. */
static void look_row(overlay_row_t *out)
{
    uint32_t first = character_model_roster_cut_first();
    uint32_t id;

    out->kind = OVERLAY_ROW_ACTION;
    overlay_row_label(out->label, look_open ? "Cut character to look like (pick one)"
                                            : "Cut character to look like");
    text_format(out->value, sizeof out->value, "None");
    for (id = first; id < character_model_count(); ++id) {
        if (character_model_is_current(id)) {
            text_format(out->value, sizeof out->value, "%s",
                        entity_name_of(character_model_roster_asset(id)));
            return;
        }
    }
}

static void body_row(uint32_t index, overlay_row_t *out)
{
    uint32_t    id   = character_model_roster_cut_first() + index;
    const char *name = character_model_name(id);
    char        line[OVERLAY_LABEL_MAX];

    out->kind = OVERLAY_ROW_CHOICE;
    text_format(line, sizeof line, "    %s", name != NULL ? name : "");
    overlay_row_label(out->label, line);
    out->on        = character_model_is_current(id);
    out->available = character_model_is_available(id);
}

static void note_row(const char *text, overlay_row_t *out)
{
    out->kind = OVERLAY_ROW_INFO;
    overlay_row_label(out->label, text);
    out->available = false;   /* a note, never clicked */
}

void overlay_cut_row(uint32_t slot, overlay_row_t *out)
{
    npc_spawner_kind_t kind;
    uint32_t           at;
    uint32_t           index;
    char               line[OVERLAY_LABEL_MAX];

    if (out == NULL) {
        return;
    }
    overlay_row_defaults(out);
    switch (what_is(slot, &at, &index)) {
    case CUT_ROW_LIST:
        out->kind = OVERLAY_ROW_ACTION;
        text_format(line, sizeof line, lists[at].open ? "%s (pick one)" : "%s", lists[at].label);
        overlay_row_label(out->label, line);
        name_the_choice(chosen_on(lists[at].section, &kind), &kind, out);
        out->available = why_not == NULL;
        break;
    case CUT_ROW_ENTRY:
        entry_row(lists[at].kind[index], out);
        break;
    case CUT_ROW_PLACE:
        out->kind = OVERLAY_ROW_ACTION;
        overlay_row_label(out->label, "Place with the mouse");
        out->available = why_not == NULL && chosen_here(&kind) && spawn_place_state()->available;
        if (chosen_here(&kind)) {
            name_the_choice(true, &kind, out);
        }
        break;
    case CUT_ROW_NOTE:
        note_row("    Behaviour and remove: Entity spawner", out);
        break;
    case CUT_ROW_WHY:
        text_format(line, sizeof line, "    Why: %s", why_not);
        note_row(line, out);
        break;
    case CUT_ROW_LOOK:
        look_row(out);
        return;    /* the swap answers for itself and owes the spawner no reason */
    case CUT_ROW_BODY:
        body_row(index, out);
        return;
    case CUT_ROW_NOTHING:
    default:
        overlay_row_label(out->label, "");    /* past the end; a blank shows the caller's bug */
        out->available = false;
        return;
    }
    if (why_not != NULL) {
        out->reason = (uint32_t)OVERLAY_REASON_SPAWNER;   /* the row that says why is right here */
    }
}

bool overlay_cut_toggle(uint32_t slot)
{
    uint32_t at;
    uint32_t index;

    switch (what_is(slot, &at, &index)) {
    case CUT_ROW_LIST:
        lists[at].open = !lists[at].open;
        if (lists[at].open) {
            npc_spawner_refresh();   /* counted again, in case the level changed in place */
        }
        return true;
    case CUT_ROW_ENTRY:
        npc_spawner_choose((int32_t)lists[at].kind[index]);
        lists[at].open = false;
        return true;
    case CUT_ROW_PLACE:
        spawn_place_ask(spawn_place_state(), true);
        return true;
    case CUT_ROW_LOOK:
        look_open = !look_open;
        return true;
    case CUT_ROW_BODY:
        /* Pressing the one that is worn goes back to the player's own body, as in Appearance. */
        look_open = false;
        return character_model_select(character_model_roster_cut_first() + index);
    default:
        return false;
    }
}
