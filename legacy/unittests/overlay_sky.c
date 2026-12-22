/* overlay_sky.c: the Sky group of the OpenPhantom tab, held against the sky DLL it writes for.
 *
 * The panel keeps its own copy of the style names, because the two DLLs share nothing at run
 * time. This program links the sky DLL's own list beside it, so a style added or renamed on one
 * side and not the other stops the build's tests. It also walks the group by position under the
 * engine's heading, holds the variation's track to the sky DLL's range, and reads the shipped
 * settings file for the two defaults.
 *
 * No test process loads editor_b3d_compatibility.dll, so every row here is unoffered and a press
 * writes nothing; the round trip through the file is driven through the row functions instead.
 */
#include "unittest.h"

#include "overlay_model.h"
#include "overlay_number.h"
#include "overlay_row_ids.h"
#include "overlay_rows.h"
#include "overlay_sky.h"
#include "sky_procedural.h"
#include "sky_reach.h"
#include "sky_style_row.h"

#include "common/sky_setting.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include <windows.h>

static overlay_row_t row;

static void test_the_two_lists(void)
{
    uint32_t style;
    uint32_t differ = 0;

    ut_section("the panel's list and the sky DLL's styles");
    ut_check(strcmp(sky_style_row_name(SKY_STYLE_LEVELS_OWN), "Level's own") == 0,
             "the first entry is the level's own sky, which is Sky=0");
    ut_check((uint32_t)SKY_STYLE_COUNT == sky_procedural_style_count(),
             "the panel lists as many styles as the sky DLL makes");
    ut_check(SKY_PROCEDURAL_NONE == (uint32_t)SKY_STYLE_LEVELS_OWN &&
                 sky_procedural_style_name(SKY_PROCEDURAL_NONE) == NULL,
             "and the number the panel writes for the level's own is the one the sky DLL makes "
             "nothing for");
    for (style = 1u; style <= sky_procedural_style_count(); ++style) {
        const char *panel = sky_style_row_name((int32_t)style);
        const char *made  = sky_procedural_style_name(style);

        ut_checkf(panel != NULL && made != NULL && strcmp(panel, made) == 0,
                  "style %u is \"%s\" on both sides", (unsigned)style,
                  made != NULL ? made : "(none)");
        differ += (panel != NULL && made != NULL && strcmp(panel, made) == 0) ? 0u : 1u;
    }
    ut_check(differ == 0u, "so the two lists agree name by name and in order");
    ut_check(sky_style_row_name(SKY_STYLE_ENTRIES) == NULL && sky_style_row_name(-1) == NULL &&
                 sky_procedural_style_name(sky_procedural_style_count() + 1u) == NULL,
             "and neither names anything past its end");
}

static void test_the_group(void)
{
    uint32_t slot;
    uint32_t wrong = 0;

    ut_section("the Sky group, under the engine's rows");
    overlay_model_reset();
    overlay_model_set_tab(OVERLAY_TAB_OPENPHANTOM);
    overlay_model_rebuild();
    ut_check(overlay_model_row_count() == HEADINGS,
             "it starts folded like every other heading");
    overlay_model_toggle_group((uint32_t)OVERLAY_GROUP_OPENPHANTOM);
    overlay_model_toggle_group((uint32_t)OVERLAY_GROUP_OPENPHANTOM_SPAWN);
    overlay_model_toggle_group((uint32_t)OVERLAY_GROUP_OPENPHANTOM_FREECAM);
    overlay_model_toggle_group((uint32_t)OVERLAY_GROUP_OPENPHANTOM_LEVELS);
    overlay_model_toggle_group((uint32_t)OVERLAY_GROUP_OPENPHANTOM_PICTURE);
    overlay_model_toggle_group((uint32_t)OVERLAY_GROUP_OPENPHANTOM_SKY);
    overlay_model_rebuild();
    ut_check(overlay_model_row(SKY_ROW(0u) - 1u, &row) && row.kind == OVERLAY_ROW_GROUP &&
                 strcmp(row.label, "Sky") == 0,
             "its heading follows the last fog row, which is the end of the engine's heading");
    ut_check(overlay_model_row_count() ==
                 OPEN_ABOVE_ROWS + OVERLAY_LEVELS_ENTRY_FIRST + OVERLAY_PICTURE_ROW_COUNT +
                 OVERLAY_FOG_ROW_COUNT + OVERLAY_SKY_ROW_COUNT,
             "open, it draws the rows its count says and nothing else");
    ut_check(overlay_sky_row_count() == OVERLAY_SKY_ROW_COUNT && OVERLAY_SKY_ROW_COUNT == 16u,
             "sixteen rows: nine entries, the variation and the reach with their tracks, whose "
             "sky it is, and two notes");

    for (slot = 0; slot < (uint32_t)SKY_STYLE_ENTRIES; ++slot) {
        bool right = overlay_model_row(SKY_ROW(slot), &row) && row.kind == OVERLAY_ROW_CHOICE &&
                     strcmp(row.label, sky_style_row_name((int32_t)slot)) == 0 &&
                     row.id == SKY_FIRST_ID + slot && !row.available &&
                     row.on == (slot == (uint32_t)SKY_STYLE_LEVELS_OWN);

        wrong += right ? 0u : 1u;
    }
    ut_check(wrong == 0u,
             "the nine entries are a list in the panel's order on the group's own ids, the "
             "level's own marked while the file names no sky, all unoffered without the sky DLL");
    ut_check(!overlay_sky_toggle(4u),
             "and picking one writes nothing while editor_b3d_compatibility.dll is absent");

    ut_check(overlay_model_row(SKY_ROW(OVERLAY_SKY_VARIATION_SLOT), &row) &&
                 row.kind == OVERLAY_ROW_VALUE && strcmp(row.label, "Variation (1 to 100)") == 0 &&
                 row.id == SKY_FIRST_ID + OVERLAY_SKY_VARIATION_SLOT && !row.available,
             "under the list, the variation is a typed number, unoffered here");
    ut_check(overlay_model_row(SKY_ROW(OVERLAY_SKY_TRACK_SLOT), &row) &&
                 row.kind == OVERLAY_ROW_SLIDER &&
                 row.id == SKY_FIRST_ID + OVERLAY_SKY_TRACK_SLOT,
             "with its track on the line under it");
    ut_check(overlay_model_row(SKY_ROW(OVERLAY_SKY_REACH_SLOT), &row) &&
                 row.kind == OVERLAY_ROW_VALUE && strcmp(row.label, "Reach down (0 to 90)") == 0 &&
                 row.id == SKY_FIRST_ID + OVERLAY_SKY_REACH_SLOT && !row.available &&
                 overlay_model_row(SKY_ROW(OVERLAY_SKY_REACH_TRACK), &row) &&
                 row.kind == OVERLAY_ROW_SLIDER &&
                 row.id == SKY_FIRST_ID + OVERLAY_SKY_REACH_TRACK,
             "then the reach, a typed number with its own track, unoffered here");
    ut_check(overlay_model_row(SKY_ROW(OVERLAY_SKY_NOTE_SLOT), &row) &&
                 row.kind == OVERLAY_ROW_INFO &&
                 strcmp(row.label, "    Shows wherever a level is open to") == 0 &&
                 overlay_model_row(SKY_ROW(OVERLAY_SKY_NOTE_SLOT + 1u), &row) &&
                 row.kind == OVERLAY_ROW_INFO &&
                 strcmp(row.label, "      the sky; indoors nothing changes.") == 0,
             "then two note lines saying where a sky shows");
    ut_check(overlay_model_row(SKY_ROW(OVERLAY_SKY_PER_LEVEL_SLOT), &row) &&
                 row.kind == OVERLAY_ROW_ACTION && !row.available &&
                 strcmp(row.label, "This sky is for: every level") == 0,
             "above them the button that says whose sky it is: every level's");
    ut_check(!overlay_sky_toggle(OVERLAY_SKY_NOTE_SLOT) &&
                 !overlay_sky_toggle(OVERLAY_SKY_NOTE_SLOT + 1u),
             "and a note is read, never pressed");
    ut_check(overlay_model_row(SKY_ROW(OVERLAY_SKY_ROW_COUNT), &row) &&
                 row.kind == OVERLAY_ROW_GROUP && strcmp(row.label, "Controls") == 0,
             "and the controls' heading follows its last row");

    overlay_model_toggle_group((uint32_t)OVERLAY_GROUP_OPENPHANTOM_SKY);
    overlay_model_rebuild();
    ut_check(overlay_model_row(SKY_ROW(0u) - 1u, &row) && row.kind == OVERLAY_ROW_GROUP &&
                 strcmp(row.value, "Level's own") == 0 && !row.on,
             "folded, the heading names the sky in force, unlit, since a choice is no switch");
}

static void test_the_variation(void)
{
    overlay_number_t limits;

    ut_section("the variation's track");
    ut_check(overlay_sky_slider_limits(OVERLAY_SKY_TRACK_SLOT, &limits) &&
                 limits.minimum == 1.0f && limits.maximum == 100.0f && limits.step == 1.0f &&
                 limits.coarse == 10.0f && limits.has_standard && limits.standard == 1.0f,
             "it runs 1 to 100 in whole numbers, tens held, back to 1");
    ut_check(limits.minimum == (float)SKY_PROCEDURAL_VARIATION_MIN &&
                 limits.maximum == (float)SKY_PROCEDURAL_VARIATION_MAX,
             "which is the range the sky DLL makes skies for");
    ut_check(!overlay_sky_slider_limits(0u, &limits) && !overlay_sky_commit(0u, "5"),
             "an entry of the list has no track and takes no number");
    ut_check(!overlay_sky_commit(OVERLAY_SKY_VARIATION_SLOT, "12"),
             "and a typed number is refused while the sky DLL is absent");
    ut_check(overlay_sky_slider_limits(OVERLAY_SKY_REACH_TRACK, &limits) &&
                 limits.minimum == 0.0f && limits.maximum == 90.0f && limits.step == 1.0f &&
                 limits.coarse == 10.0f && limits.has_standard && limits.standard == 90.0f,
             "the reach runs 0 to 90 degrees in whole numbers, tens held, back to 90");
    ut_check(limits.maximum == (float)SKY_REACH_MAX_DEG,
             "which is as far as the sky DLL brings a sky down");
}

/* The shipped file, read with the profile API rather than through ini.c, which only ever reads
 * the file beside the running program. */
static int32_t shipped(const char *key, int32_t absent)
{
    return (int32_t)GetPrivateProfileIntA("editor_b3d_compatibility", key, absent, SHIPPED_INI);
}

static void test_the_defaults(void)
{
    float variation = 0.0f;
    float reach = 0.0f;

    ut_section("the defaults, in the code and in the shipped file");
    ut_check(sky_style_row_get() == SKY_STYLE_LEVELS_OWN,
             "with no key in the file the row reads the level's own");
    ut_check(sky_variation_row_get(&variation) && variation == SKY_VARIATION_STANDARD &&
                 SKY_VARIATION_STANDARD == 1.0f,
             "and the variation reads 1");
    ut_check(shipped("Sky", -1) == SKY_STYLE_LEVELS_OWN,
             "the shipped file says Sky=0, the same as the code's default");
    ut_check(shipped("SkyVariation", -1) == (int32_t)SKY_VARIATION_STANDARD,
             "and SkyVariation=1, the same as the code's default");
    ut_check(sky_reach_row_get(&reach) && reach == SKY_REACH_STANDARD &&
                 shipped("SkyReach", -1) == (int32_t)SKY_REACH_STANDARD,
             "the reach reads 90 with no key, and the shipped file says SkyReach=90");
}

/* The Sky heading wherever the folds above it have put it. */
static bool sky_heading(overlay_row_t *out)
{
    uint32_t i;

    for (i = 0; i < overlay_model_row_count(); ++i) {
        if (overlay_model_row(i, out) && out->kind == OVERLAY_ROW_GROUP &&
            strcmp(out->label, "Sky") == 0) {
            return true;
        }
    }
    return false;
}

/* No level is loaded in a test process, so what a level's own key is called is asked directly, and
 * the switch is held to changing nothing while there is no level to have a sky of its own. */
static void test_a_sky_a_level(void)
{
    char key[SKY_SETTING_KEY_MAX];

    ut_section("a sky for each level");
    sky_setting_key("SkyReach", "coruscnt", key, sizeof key);
    ut_check(strcmp(key, "SkyReach.coruscnt") == 0, "a level's key is the shared one and its name");
    sky_setting_key("Sky", "", key, sizeof key);
    ut_check(strcmp(key, "Sky") == 0, "and without a name it is the shared one");
    ut_check(!sky_setting_per_level() && sky_setting_set_per_level(true) &&
                 sky_setting_per_level(),
             "the switch is off with no key, and keeps what it is given");
    ut_check(sky_style_row_set(3) && sky_setting_set_per_level(false) && sky_style_row_get() == 3,
             "in the menus a choice goes to the key all levels share");
    ut_check(sky_style_row_set(SKY_STYLE_LEVELS_OWN), "which is put back");
    ut_check(shipped("SkyPerLevel", -1) == 0, "the shipped file has the switch off");
}

static void test_the_file(void)
{
    float variation = 0.0f;
    float reach = 0.0f;

    ut_section("what the rows write, read back");
    ut_check(sky_style_row_set(4) && sky_style_row_get() == 4,
             "a sky written is the sky read back");
    overlay_model_reset();
    overlay_model_set_tab(OVERLAY_TAB_OPENPHANTOM);
    overlay_model_rebuild();
    ut_check(sky_heading(&row) && strcmp(row.value, "Starry night") == 0,
             "and the folded heading follows the file, naming the new sky");
    ut_check(!sky_style_row_set(SKY_STYLE_ENTRIES) && !sky_style_row_set(-1) &&
                 sky_style_row_get() == 4,
             "a number that is no entry is refused and leaves the file alone");
    ut_check(sky_variation_row_set(250.0f) && sky_variation_row_get(&variation) &&
                 variation == 100.0f,
             "a variation past the top is written as 100");
    ut_check(sky_variation_row_set(0.4f) && sky_variation_row_get(&variation) &&
                 variation == 1.0f,
             "one under the bottom is written as 1");
    ut_check(sky_variation_row_set(41.6f) && sky_variation_row_get(&variation) &&
                 variation == 42.0f,
             "a fraction is rounded to the nearest whole number");
    ut_check(sky_variation_row_set(NAN) && sky_variation_row_get(&variation) &&
                 variation == SKY_VARIATION_STANDARD,
             "and a NaN is written as the standard rather than as a number nobody chose");
    ut_check(sky_reach_row_set(-5.0f) && sky_reach_row_get(&reach) && reach == 0.0f &&
                 sky_reach_row_set(120.0f) && sky_reach_row_get(&reach) && reach == 90.0f &&
                 sky_reach_row_set(44.5f) && sky_reach_row_get(&reach) && reach == 45.0f,
             "the reach is clamped to 0 to 90 and rounded, the same way");
    ut_check(sky_style_row_set(SKY_STYLE_LEVELS_OWN) &&
                 sky_variation_row_set(SKY_VARIATION_STANDARD) &&
                 sky_reach_row_set(SKY_REACH_STANDARD),
             "the three keys are put back for whatever runs next");
}

int main(void)
{
    test_the_two_lists();
    test_the_group();
    test_the_variation();
    test_the_defaults();
    test_a_sky_a_level();
    test_the_file();
    return ut_summary("the Sky group");
}
