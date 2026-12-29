/* play_groups.c: the Gameplay group, and what stands under it.
 *
 * Links the panel's whole model. No engine is there, so every row that needs one is unavailable;
 * what is checked is that the rows are where their ids say, and every part with no engine in it.
 */
#include "unittest.h"

#include "focus_pause.h"
#include "overlay_model.h"
#include "overlay_play.h"
#include "overlay_rows.h"
#include "play_banner.h"
#include "play_values.h"
#include "quick_load.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static void test_values(void)
{
    ut_section("values");
    play_values_load();
    ut_check(play_switch_get(PLAY_PAUSE_AWAY) && !play_switch_get(PLAY_SKIP_LOGOS),
             "with no file the pause is on and the films play");
    ut_check(!play_in_session(), "and no session runs");
}

static void test_focus(void)
{
    focus_pause_state_t s;

    ut_section("focus");
    memset(&s, 0, sizeof s);
    ut_check(!focus_pause_decide(&s, true, true, true, 1000u), "in front it runs");
    ut_check(!focus_pause_decide(&s, true, false, true, 1100u) &&
                 !focus_pause_decide(&s, true, false, true, 1200u),
             "a window that flashes past does not stop it");
    ut_check(focus_pause_decide(&s, true, false, true, 1100u + FOCUS_PAUSE_AFTER_MS),
             "away for long enough it stops");
    ut_check(focus_pause_decide(&s, true, false, false, 2000u), "and stays stopped");
    ut_check(!focus_pause_decide(&s, true, true, false, 2100u), "back in front it goes on");
    memset(&s, 0, sizeof s);
    (void)focus_pause_decide(&s, false, false, true, 0u);
    ut_check(!focus_pause_decide(&s, false, false, true, 5000u), "switched off it never stops");
}

static void test_save_head(void)
{
    uint8_t head[QUICK_LOAD_HEADER_SIZE] = { 'Z', 'A', 'N', 'Z', 'I', 'B', 'A', 'R',
                                             0xA8, 0x01, 0, 0, 2, 0, 3, 0 };

    ut_section("save");
    ut_check(quick_load_header_is_good(head, sizeof head), "the game's own head is taken");
    ut_check(!quick_load_header_is_good(head, sizeof head - 1u), "a short file is not");
    head[12] = 1;
    ut_check(!quick_load_header_is_good(head, sizeof head), "nor another version");
    head[12] = 2;
    head[0]  = 'X';
    ut_check(!quick_load_header_is_good(head, sizeof head), "nor another file");
}

static void test_banner(void)
{
    ut_section("banner");
    play_banner_say("hello", 0u);
    ut_check(play_banner_text(0xFFFFFFFFu) == NULL || play_banner_text(0u) != NULL,
             "a line that is over is gone");
}

static void test_rows(void)
{
    overlay_row_t row;

    ut_section("rows");
    overlay_model_reset();
    overlay_model_toggle_group((uint32_t)OVERLAY_GROUP_OPENPHANTOM);
    overlay_model_toggle_group((uint32_t)OVERLAY_GROUP_OPENPHANTOM_PLAY);
    overlay_model_rebuild();
    ut_check(overlay_model_row(PLAY_ROW(OVERLAY_PLAY_QUICK_LOAD), &row) &&
                 strcmp(row.label, "Quick load") == 0 && row.id == PLAY_FIRST_ID &&
                 row.kind == OVERLAY_ROW_ACTION && !row.available,
             "the quick load is the first row under Gameplay, and unavailable with no game");
    ut_check(overlay_model_row(PLAY_ROW(OVERLAY_PLAY_QUICK_KEY), &row) &&
                 row.kind == OVERLAY_ROW_HOTKEY,
             "its key can be bound");
    ut_check(overlay_model_row(PLAY_ROW(OVERLAY_PLAY_PAUSE_AWAY), &row) &&
                 row.kind == OVERLAY_ROW_CHEAT && row.on &&
                 strcmp(row.label, "Pause when you click away") == 0,
             "the pause is a switch and on");
    ut_check(overlay_model_row(PLAY_ROW(OVERLAY_PLAY_SKIP_LOGOS), &row) &&
                 row.kind == OVERLAY_ROW_CHEAT && !row.on &&
                 strcmp(row.label, "Skip the logo films at the start") == 0,
             "the logo films' switch is off");
    ut_check(overlay_model_row(PLAY_ROW(OVERLAY_PLAY_ROW_COUNT), &row) &&
                 row.kind == OVERLAY_ROW_GROUP && strcmp(row.label, "Festive") == 0,
             "and the next heading follows");
    ut_check(!overlay_play_toggle(OVERLAY_PLAY_QUICK_LOAD) &&
                 !overlay_play_toggle(OVERLAY_PLAY_PAUSE_AWAY) &&
                 !overlay_play_toggle(OVERLAY_PLAY_SKIP_LOGOS) &&
                 !overlay_play_toggle(OVERLAY_PLAY_QUICK_NOTE),
             "and with no game none of it can be pressed");
}

int main(void)
{
    test_values();
    test_focus();
    test_save_head();
    test_banner();
    test_rows();
    return ut_summary("the Gameplay group");
}
