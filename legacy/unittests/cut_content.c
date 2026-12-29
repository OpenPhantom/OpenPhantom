/* cut_content.c: the characters and models the game ships and never shows.
 *
 * What the table claims about each file is a fact about the retail data, so every row is held
 * against the table generated from the archive and the eleven levels: the file exists, it has a
 * clip, no retail placement uses it. A row that fails is either a misspelt name, which would never
 * be offered and nobody would notice, or a file the game does use, which is not cut.
 */
#include "unittest.h"

#include "cut_content.h"
#include "entity_names.h"
#include "entity_offer.h"

#include <string.h>

static void the_table(void)
{
    uint32_t characters = 0;
    uint32_t wearable = 0;
    uint32_t i;

    ut_section("every file of the cut content");
    for (i = 0; i < CUT_CONTENT_ROWS; ++i) {
        const cut_content_row_t  *row = cut_content_at(i);
        const entity_class_row_t *data = entity_offer_row(row->file);
        entity_facts_t            facts;
        entity_offer_t            offer;

        ut_checkf(data != NULL && data->clips > 0u && data->placements == 0u,
                  "%s is in the archive with a clip, and no retail level places it", row->file);
        entity_offer_row_facts(data, &facts);
        offer = entity_offer_judge(row->file, &facts);
        ut_checkf(offer.verdict == ENTITY_OFFERED &&
                      offer.section == (row->kind == CUT_CHARACTER ? ENTITY_SECTION_CUT_FIGURES
                                                                   : ENTITY_SECTION_CUT_MODELS),
                  "%s is offered to the spawner, on the shelf of its kind", row->file);
        ut_checkf(entity_name_of(row->file) != NULL, "%s has a name a person reads", row->file);
        ut_checkf(facts.body == (row->kind == CUT_CHARACTER),
                  "%s has a head or a chest when it is a character and not when it is a model",
                  row->file);
        ut_checkf(entity_offer_stands_still(row->file) == (row->kind == CUT_MODEL),
                  "%s only stands still when it is a model", row->file);
        ut_checkf(!row->wearable || row->kind == CUT_CHARACTER, "%s is worn only as a character",
                  row->file);
        characters += row->kind == CUT_CHARACTER ? 1u : 0u;
        wearable   += row->wearable ? 1u : 0u;
        if (i > 0u && cut_content_at(i - 1u)->kind == row->kind) {
            ut_checkf(_stricmp(entity_name_of(cut_content_at(i - 1u)->file),
                               entity_name_of(row->file)) < 0,
                      "%s stands in the order of the names, with no name twice", row->file);
        }
    }
    ut_check(characters == 25u && CUT_CONTENT_ROWS - characters == 10u,
             "twenty five characters and ten models");
    ut_check(wearable == CUT_CONTENT_WEARABLE, "and the count of the wearable ones is the table's");
}

static void the_questions(void)
{
    uint32_t i;
    uint32_t bodies = 0;

    ut_section("what is asked of it");
    ut_check(cut_content_kind("BARADA.BAF") == CUT_CHARACTER &&
                 cut_content_kind("falcor.baf") == CUT_MODEL,
             "a file is found case aside");
    ut_check(cut_content_kind("baron.baf") == CUT_NONE && cut_content_kind("barada") == CUT_NONE &&
                 cut_content_kind(NULL) == CUT_NONE,
             "a file the game uses, half a name and no name are not cut");
    ut_check(cut_content_kind("pwrbinoc.baf") == CUT_NONE &&
                 cut_content_kind("pwrlizrd.baf") == CUT_NONE,
             "and neither are the binoculars and the lizard, which a script gives the player");
    ut_check(cut_content_at(CUT_CONTENT_ROWS) == NULL, "one past the end is no row");
    for (i = 0; cut_content_wearable_at(i) != NULL; ++i) {
        bodies += cut_content_kind(cut_content_wearable_at(i)) == CUT_CHARACTER ? 1u : 0u;
    }
    ut_check(i == CUT_CONTENT_WEARABLE && bodies == i,
             "the wearable bodies are walked by a number of their own, each a character");
}

int main(void)
{
    the_table();
    the_questions();
    return ut_summary("cut content");
}
