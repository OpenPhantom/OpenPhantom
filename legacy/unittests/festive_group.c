/* festive_group.c: the Festive group of the OpenPhantom tab, walked by position.
 *
 * The button for all of it, snow's switch, its four numbers with a track each, the footprints and
 * settling switches, the hats' switch with its four numbers and their reset, the snowballs' switch
 * with its notes, the candy canes' switch with the cane's look and the four features without
 * settings, in the order they are drawn, on the group's own block of ids, with the limits each
 * track is dragged within. No test process loads the DLLs they
 * belong to, so every row is unoffered here, and a press, a typed number or a drag writes nothing;
 * the numbers are unittests/snow_tuning_row.c's, unittests/hats_tuning_row.c's and
 * unittests/candy_canes_row.c's. Split out of overlay_groups.c, which sat at the size limit.
 */
#include "unittest.h"

#include "overlay_festive.h"
#include "overlay_model.h"
#include "overlay_number.h"
#include "overlay_row_ids.h"
#include "overlay_rows.h"
#include "candy_canes_row.h"
#include "hats_tuning_row.h"
#include "snow_tuning_row.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static overlay_row_t row;

/* A number row of the Festive group at `slot` and the track under it. */
static void festive_number(uint32_t slot, const char *label)
{
    ut_checkf(overlay_model_row(FEST_ROW(slot), &row) && row.kind == OVERLAY_ROW_VALUE &&
                  strcmp(row.label, label) == 0 && row.id == FESTIVE_FIRST_ID + slot &&
                  !row.available,
              "slot %u is \"%s\", a typed number on the group's own id, unoffered here",
              (unsigned)slot, label);
    ut_checkf(overlay_model_row(FEST_ROW(slot + 1u), &row) &&
                  row.kind == OVERLAY_ROW_SLIDER && row.id == FESTIVE_FIRST_ID + slot + 1u,
              "and slot %u is its track, directly under it", (unsigned)(slot + 1u));
}

static void festive_limits(uint32_t slot, float least, float most, float step, float coarse,
                           float standard, const char *what)
{
    overlay_number_t limits;

    ut_check(overlay_festive_slider_limits(slot, &limits) && limits.minimum == least &&
                 limits.maximum == most && limits.step == step && limits.coarse == coarse &&
                 limits.has_standard && limits.standard == standard,
             what);
}

static void test_festive_group(void)
{
    ut_section("the Festive group, the seasonal switches under the cheats");
    overlay_model_reset();
    overlay_model_set_tab(OVERLAY_TAB_OPENPHANTOM);
    overlay_model_toggle_group((uint32_t)OVERLAY_GROUP_OPENPHANTOM);
    overlay_model_toggle_group((uint32_t)OVERLAY_GROUP_OPENPHANTOM_FESTIVE);
    overlay_model_rebuild();
    ut_check(overlay_model_row(FEST_ROW(0u) - 1u, &row) && row.kind == OVERLAY_ROW_GROUP &&
                 strcmp(row.label, "Festive") == 0,
             "its heading follows the cheats group's last row");
    ut_check(overlay_model_row(FEST_ROW(0u), &row) && row.kind == OVERLAY_ROW_ACTION &&
                 strcmp(row.label, "Turn everything festive ON") == 0 &&
                 row.id == FESTIVE_FIRST_ID && !row.available && !overlay_festive_toggle(0u),
             "the button for all of it is its first row, on the group's own base, unoffered "
             "without any of the DLLs");
    ut_check(overlay_model_row(FEST_ROW(2u), &row) && row.kind == OVERLAY_ROW_CHEAT &&
                 strcmp(row.label, "Snow") == 0 && row.id == FESTIVE_FIRST_ID + 2u,
             "the snow switch comes next, past a line");
    ut_check(!row.available,
             "unoffered in a process without snow_mode.dll, which no test process loads");
    festive_number(3u, "Flakes (0 to 2000)");
    festive_number(5u, "Flake size (0.5 to 3)");
    festive_number(7u, "Fall speed (0.25 to 3)");
    festive_number(9u, "Floor snow (0 to 1)");
    ut_check(overlay_model_row(FEST_ROW(11u), &row) && row.kind == OVERLAY_ROW_ACTION &&
                 strcmp(row.label, "Reset snow numbers to defaults") == 0 &&
                 row.id == FESTIVE_FIRST_ID + 11u && !row.available,
             "under the numbers, the button that puts the four back, unoffered here");
    ut_check(!overlay_festive_toggle(11u),
             "and pressing it writes nothing while snow_mode.dll is absent");
    ut_check(overlay_model_row(FEST_ROW(12u), &row) && row.kind == OVERLAY_ROW_CHEAT &&
                 strcmp(row.label, "Footprints in the snow") == 0 &&
                 row.id == FESTIVE_FIRST_ID + 12u && !row.available,
             "then the footprints switch, unoffered here");
    ut_check(overlay_model_row(FEST_ROW(13u), &row) && row.kind == OVERLAY_ROW_INFO &&
                 strcmp(row.label, "    Footprints appear once the snow") == 0 &&
                 overlay_model_row(FEST_ROW(14u), &row) && row.kind == OVERLAY_ROW_INFO &&
                 strcmp(row.label, "      on the ground is thick enough.") == 0,
             "under it, two indented note lines saying the prints wait for the snow");
    ut_check(!overlay_festive_toggle(13u) && !overlay_festive_toggle(14u),
             "and a note is read, never pressed");
    ut_check(overlay_model_row(FEST_ROW(15u), &row) && row.kind == OVERLAY_ROW_CHEAT &&
                 strcmp(row.label, "Snow settles") == 0 &&
                 row.id == FESTIVE_FIRST_ID + 15u && !row.available,
             "then the settling switch, unoffered here as well");
    ut_check(!overlay_festive_toggle(12u) && !overlay_festive_toggle(15u),
             "neither switch can be flipped while snow_mode.dll is absent");
    ut_check(overlay_model_row(FEST_ROW(17u), &row) && row.kind == OVERLAY_ROW_CHEAT &&
                 strcmp(row.label, "Santa hats") == 0 &&
                 row.id == FESTIVE_FIRST_ID + 17u && !row.available,
             "the hats' switch after the snow's rows, unoffered without santa_hats.dll");
    ut_check(!overlay_festive_toggle(17u),
             "and it cannot be flipped while santa_hats.dll is absent");
    ut_check(overlay_model_row(FEST_ROW(OVERLAY_FESTIVE_ROW_COUNT), &row) &&
                 row.kind == OVERLAY_ROW_GROUP && strcmp(row.label, "Free camera") == 0,
             "and the free camera's heading follows its last row");

    /* The tracks' numbers are asked of the group by slot, as the cheats' are by id below: a
     * row that is not offered answers nothing through the model. */
    festive_limits(4u, SNOW_FLAKES_LEAST, SNOW_FLAKES_MOST, 10.0f, 100.0f, 700.0f,
                   "the flake count runs 0 to 2000 in tens, hundreds held, back to 700");
    festive_limits(6u, 0.5f, 3.0f, 0.05f, 0.25f, 1.0f,
                   "the flake size runs 0.5 to 3 in 0.05s, 0.25s held, back to 1");
    festive_limits(8u, 0.25f, 3.0f, 0.05f, 0.25f, 1.0f,
                   "the fall speed runs 0.25 to 3 in 0.05s, 0.25s held, back to 1");
    festive_limits(10u, 0.0f, 1.0f, 0.01f, 0.1f, 0.7f,
                   "the floor snow runs 0 to 1 in hundredths, tenths held, back to 0.7");
    ut_check(!overlay_festive_commit(3u, "500") && !overlay_festive_slider_set(4u, 0.5f),
             "and while snow_mode.dll is absent neither a typed number nor a drag writes "
             "anything");
}

/* The hat's four numbers and their reset, directly under its switch. The group is left open by
 * the test above. */
static void test_festive_hats(void)
{
    ut_section("the hat's numbers, under the Santa hats switch");
    festive_number(18u, "Hat size (0.5 to 2)");
    festive_number(20u, "Hat fold (0 to 180)");
    festive_number(22u, "Hat flop (0 to 1)");
    festive_number(24u, "Bobble size (0.1 to 0.6)");
    ut_check(overlay_model_row(FEST_ROW(26u), &row) && row.kind == OVERLAY_ROW_ACTION &&
                 strcmp(row.label, "Reset hat to defaults") == 0 &&
                 row.id == FESTIVE_FIRST_ID + 26u && !row.available,
             "under the hat's numbers, the button that puts the four back, unoffered here");
    ut_check(!overlay_festive_toggle(26u),
             "and pressing it writes nothing while santa_hats.dll is absent");
    festive_limits(19u, HATS_SIZE_LEAST, HATS_SIZE_MOST, 0.05f, 0.25f, 1.0f,
                   "the hat size runs 0.5 to 2 in 0.05s, 0.25s held, back to 1");
    festive_limits(21u, HATS_FOLD_LEAST, HATS_FOLD_MOST, 1.0f, 10.0f, 140.0f,
                   "the hat fold runs 0 to 180 in degrees, tens held, back to 140");
    festive_limits(23u, HATS_FLOP_LEAST, HATS_FLOP_MOST, 0.01f, 0.1f, 0.5f,
                   "the hat flop runs 0 to 1 in hundredths, tenths held, back to 0.5");
    festive_limits(25u, HATS_BOBBLE_LEAST, HATS_BOBBLE_MOST, 0.01f, 0.05f, 0.28f,
                   "the bobble size runs 0.1 to 0.6 in hundredths, 0.05s held, back to 0.28");
    ut_check(!overlay_festive_commit(18u, "1.5") && !overlay_festive_slider_set(21u, 0.5f),
             "and while santa_hats.dll is absent neither a typed number nor a drag writes "
             "anything to the hat");
}

/* The snowballs' switch and the notes that say whose picture it is. */
static void test_festive_snowballs(void)
{
    ut_section("the snowball grenades");
    ut_check(overlay_model_row(FEST_ROW(28u), &row) && row.kind == OVERLAY_ROW_CHEAT &&
                 strcmp(row.label, "Snowball grenades") == 0 &&
                 row.id == FESTIVE_FIRST_ID + 28u && !row.available,
             "the switch follows the hat's reset, unoffered without snowballs.dll");
    ut_check(!overlay_festive_toggle(28u),
             "and it cannot be flipped while snowballs.dll is absent");
    ut_check(overlay_model_row(FEST_ROW(29u), &row) && row.kind == OVERLAY_ROW_INFO &&
                 strcmp(row.label, "    In multiplayer each player turns") == 0 &&
                 overlay_model_row(FEST_ROW(30u), &row) && row.kind == OVERLAY_ROW_INFO &&
                 strcmp(row.label, "      this on to see it. Snowballs") == 0 &&
                 overlay_model_row(FEST_ROW(31u), &row) && row.kind == OVERLAY_ROW_INFO &&
                 strcmp(row.label, "      hurt as much as grenades do.") == 0,
             "under it, three note lines: each player's own picture, and no softer");
    ut_check(!overlay_festive_toggle(29u) && !overlay_festive_toggle(30u) &&
                 !overlay_festive_toggle(31u),
             "and the notes are read, never pressed");
}

/* The candy canes' switch with its look under it. */
static void test_festive_canes(void)
{
    ut_section("the candy cane lightsabers");
    ut_check(overlay_model_row(FEST_ROW(33u), &row) && row.kind == OVERLAY_ROW_CHEAT &&
                 strcmp(row.label, "Candy cane lightsabers") == 0 &&
                 row.id == FESTIVE_FIRST_ID + 33u && !row.available,
             "the switch follows the snowballs' notes, unoffered without candy_canes.dll");
    ut_check(overlay_model_row(FEST_ROW(34u), &row) && row.kind == OVERLAY_ROW_CHEAT &&
                 strcmp(row.label, "Straight end") == 0 && !row.available &&
                 overlay_model_row(FEST_ROW(35u), &row) && row.kind == OVERLAY_ROW_CHEAT &&
                 strcmp(row.label, "Blade's own colour") == 0 && !row.available,
             "then the straight end's switch and the colour's");
    festive_number(36u, "Stripes (4 to 14)");
    festive_number(38u, "Thickness (0.5 to 2)");
    ut_check(overlay_model_row(FEST_ROW(40u), &row) && row.kind == OVERLAY_ROW_ACTION &&
                 strcmp(row.label, "Reset candy canes to defaults") == 0 && !row.available,
             "under them, the button that puts the look back");
    ut_check(overlay_model_row(FEST_ROW(41u), &row) && row.kind == OVERLAY_ROW_INFO &&
                 strcmp(row.label, "    In multiplayer each player turns") == 0 &&
                 overlay_model_row(FEST_ROW(42u), &row) && row.kind == OVERLAY_ROW_INFO &&
                 strcmp(row.label, "      this on to see it.") == 0,
             "and two note lines saying whose picture it is");
    ut_check(!overlay_festive_toggle(33u) && !overlay_festive_toggle(34u) &&
                 !overlay_festive_toggle(35u) && !overlay_festive_toggle(40u) &&
                 !overlay_festive_commit(36u, "10") && !overlay_festive_slider_set(39u, 0.5f),
             "while candy_canes.dll is absent none of them writes anything");
    festive_limits(37u, CANES_STRIPES_LEAST, CANES_STRIPES_MOST, 1.0f, 2.0f, 8.0f,
                   "the stripes run 4 to 14 by one, twos held, back to 8");
    festive_limits(39u, CANES_THICKNESS_LEAST, CANES_THICKNESS_MOST, 0.05f, 0.25f, 1.0f,
                   "the thickness runs 0.5 to 2 in 0.05s, 0.25s held, back to 1");
}

/* The four features that are one switch each, last in the group. */
static void test_festive_last(void)
{
    static const char *const LABEL[] = { "Presents for pickups", "Red and green blaster bolts",
                                         "Jingle bells", "Snowmen" };
    uint32_t i;

    ut_section("the four without settings");
    for (i = 0; i < 4u; ++i) {
        ut_checkf(overlay_model_row(FEST_ROW(44u + i), &row) && row.kind == OVERLAY_ROW_CHEAT &&
                      strcmp(row.label, LABEL[i]) == 0 && row.id == FESTIVE_FIRST_ID + 44u + i &&
                      !row.available && !overlay_festive_toggle(44u + i),
                  "\"%s\" is a switch, unoffered and not flipped without its DLL", LABEL[i]);
    }
    ut_check(overlay_model_row(FEST_ROW(48u), &row) && row.kind == OVERLAY_ROW_INFO &&
                 strcmp(row.label, "    In multiplayer each player turns") == 0 &&
                 overlay_model_row(FEST_ROW(49u), &row) && row.kind == OVERLAY_ROW_INFO &&
                 strcmp(row.label, "      these on to see or hear them.") == 0,
             "and two note lines say whose they are");
}

/* The sleighs, one of which names its key. */
static void test_festive_sleighs(void)
{
    overlay_number_t limits;
    uint32_t         slot;
    uint32_t         notes = 0;

    ut_section("the sleighs");
    ut_check(overlay_model_row(FEST_ROW(51u), &row) && row.kind == OVERLAY_ROW_CHEAT &&
                 strcmp(row.label, "Vehicles as Santa sleighs") == 0 && !row.available &&
                 !overlay_festive_toggle(51u),
             "the vehicles' switch, unoffered and not flipped without its DLL");
    ut_check(overlay_model_row(FEST_ROW(52u), &row) && row.kind == OVERLAY_ROW_CHEAT &&
                 strcmp(row.label, "A sleigh to fly (key B, pad Y)") == 0 && !row.available &&
                 !overlay_festive_toggle(52u),
             "the switch that parks one, with the key and the button that get in and out");
    ut_check(overlay_model_row(FEST_ROW(53u), &row) &&
                 strcmp(row.label, "Sleigh speed (1 to 3)") == 0 &&
                 overlay_festive_slider_limits(54u, &limits) && limits.minimum == 1.0f &&
                 limits.maximum == 3.0f,
             "its speed, one to three runs");
    ut_check(overlay_model_row(FEST_ROW(55u), &row) && row.kind == OVERLAY_ROW_CHEAT &&
                 strcmp(row.label, "Stick forward climbs") == 0 && !row.available &&
                 !overlay_festive_toggle(55u),
             "which way its stick lifts the nose");
    for (slot = 56u; slot < OVERLAY_FESTIVE_ROW_COUNT; ++slot) {
        notes += (overlay_model_row(FEST_ROW(slot), &row) && row.kind == OVERLAY_ROW_INFO) ? 1u
                                                                                           : 0u;
    }
    ut_check(notes == 6u && strcmp(row.label, "    Single player only.") == 0,
             "and six note lines say how it is flown and where");
}

static bool is_one_of(uint32_t slot, const uint32_t *list, uint32_t count)
{
    uint32_t i;

    for (i = 0; i < count; ++i) {
        if (list[i] == slot) {
            return true;
        }
    }
    return false;
}

/* The features, parted by lines and told from their settings by where they start. */
static void test_festive_layout(void)
{
    static const uint32_t EDGE[] = { 0u, 2u, 17u, 28u, 33u, 44u, 45u, 46u, 47u, 51u, 52u };
    static const uint32_t LINE[] = { 1u, 16u, 27u, 32u, 43u, 50u };
    uint32_t slot;
    uint32_t wrong = 0;
    uint32_t i;

    ut_section("the group reads as its features");
    for (i = 0; i < 6u; ++i) {
        ut_checkf(overlay_model_row(FEST_ROW(LINE[i]), &row) && row.kind == OVERLAY_ROW_INFO &&
                      row.divider && row.label[0] == '\0' && !overlay_festive_toggle(LINE[i]),
                  "a line stands at slot %u, never pressed", (unsigned)LINE[i]);
    }
    for (slot = 0; slot < OVERLAY_FESTIVE_ROW_COUNT; ++slot) {
        bool at_edge = is_one_of(slot, EDGE, 11u) || is_one_of(slot, LINE, 6u);

        wrong += (overlay_model_row(FEST_ROW(slot), &row) && row.inset != at_edge) ? 0u : 1u;
    }
    ut_check(wrong == 0u,
             "the button and the ten switches start at the edge and every row that belongs to "
             "one is set in");
}

int main(void)
{
    ut_check(overlay_festive_row_count() == OVERLAY_FESTIVE_ROW_COUNT &&
                 OVERLAY_FESTIVE_ROW_COUNT == 62u,
             "the group's table draws the 62 rows its count says: the button, the snow's switch, "
             "four numbers of two rows each, the reset, the footprints switch and its two notes, "
             "settling, the hats' switch, its four numbers of two rows each and its reset, "
             "the snowballs' switch and its three notes, the candy canes' switch, two switches, "
             "two numbers of two rows each, the reset and two notes, the four without settings and "
             "their two notes, and the sleighs' two switches, a number of two rows, a switch and "
             "six notes, with a divider after the button and between the features");
    test_festive_group();
    test_festive_hats();
    test_festive_snowballs();
    test_festive_canes();
    test_festive_last();
    test_festive_sleighs();
    test_festive_layout();
    return ut_summary("the Festive group");
}
