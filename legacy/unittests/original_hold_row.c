/* original_hold_row.c: the key and the pad button of the Controls group that bring the game's own
 * movement back while held, pressed through the panel the way a player presses them.
 *
 * Through the panel, because the path is what can fail: a captured key goes to a group by the
 * highest base below the row's id, and a group with no arm of its own loses its key to the one
 * under it. Where the two rows are drawn is overlay_groups.c's. This writes the settings file and
 * puts it back.
 */
#include "unittest.h"

#include "chat_key_row.h"
#include "original_hold_row.h"
#include "overlay_controls.h"
#include "overlay_model.h"
#include "overlay_notice.h"
#include "overlay_row_ids.h"

#include "common/ini.h"

#include <stdint.h>
#include <string.h>

static overlay_row_t row;

/* Where the row with this id is drawn now; past the end when it is not. */
static uint32_t drawn_at(uint32_t id)
{
    const uint32_t count = overlay_model_row_count();
    uint32_t       i;

    for (i = 0u; i < count; ++i) {
        if (overlay_model_row(i, &row) && row.kind != OVERLAY_ROW_GROUP && row.id == id) {
            return i;
        }
    }
    return count;
}

static uint32_t key_row(void)
{
    return drawn_at(CONTROLS_FIRST_ID + 5u);
}

static uint32_t pad_row(void)
{
    return drawn_at(CONTROLS_FIRST_ID + 6u);
}

static void test_the_hold_rows(void)
{
    ut_section("the key and the button held for the original movement");
    ut_check(overlay_model_activate(key_row()) && overlay_model_is_capturing_hotkey(),
             "a press on the key row waits for a key");
    overlay_model_capture_hotkey('V');
    overlay_model_rebuild();
    ut_check(original_hold_row_key() == 'V' && overlay_model_row(key_row(), &row) &&
                 strcmp(row.value, "V") == 0,
             "the key pressed is the hold's, and no other group's row took it");
    ut_check(overlay_model_activate(key_row()), "the row again");
    overlay_model_capture_hotkey(0x10);
    ut_check(original_hold_row_key() == 'V', "Shift is refused, because it is the run key");
    ut_check(!original_hold_row_key_is('V'),
             "with free look and strafe off the key is not taken by the hold");

    ut_check(ini_write_int("enhanced_input", "FreeLook", 1) && original_hold_row_key_is('V'),
             "with free look on it is");
    ut_check(ini_write_int("enhanced_input", "OriginalMovementKey", 0) &&
                 original_hold_row_key() == 0 && !original_hold_row_key_is(0),
             "0 in the file is no key, and no key is never taken");
    (void)ini_write_string("enhanced_input", "OriginalMovementKey", NULL);
    (void)ini_write_string("enhanced_input", "FreeLook", NULL);

    ut_check(overlay_model_activate(pad_row()), "a press on the pad row is accepted");
    ut_check(strcmp(original_hold_row_button(), "RB") == 0, "and steps to the next button");
    {
        uint32_t i;

        for (i = 0u; i < 7u; ++i) {
            (void)overlay_model_activate(pad_row());
        }
    }
    ut_check(strcmp(original_hold_row_button(), "none") == 0, "the last of them is none");
    ut_check(overlay_model_activate(pad_row()) &&
                 strcmp(original_hold_row_button(), "LB") == 0,
             "and after it the list starts again");
    (void)ini_write_string("enhanced_input", "OriginalMovementButton", "LB+RB");
    ut_check(strcmp(original_hold_row_button(), "LB+RB") == 0,
             "two buttons typed into the file are shown as they are");
    (void)ini_write_string("enhanced_input", "OriginalMovementButton", NULL);
    overlay_model_rebuild();
}

/* The chat's row stands for every other key row: the refusal is asked once, before any of them. */
static void test_another_row_cannot_take_the_key(void)
{
    char       before[16];
    const bool had_key = ini_read_string("multiplayer", "ChatKey", "", before, sizeof before);

    ut_section("another row cannot take the hold's key");
    (void)ini_write_int("enhanced_input", "Strafe", 1);
    ut_check(overlay_model_activate(drawn_at(MULTIPLAYER_FIRST_ID)), "the chat's key row waits");
    overlay_model_capture_hotkey('C');
    ut_check(chat_key_row_get() != 'C',
             "with strafe on C is refused there, since every hold would open the chat");
    (void)ini_write_string("enhanced_input", "Strafe", NULL);
    ut_check(overlay_model_activate(drawn_at(MULTIPLAYER_FIRST_ID)), "again, with strafe off");
    overlay_model_capture_hotkey('C');
    ut_check(chat_key_row_get() == 'C', "and now it is taken");
    ut_check(!original_hold_row_bind('C'), "and the hold cannot be bound to the chat's key");
    (void)ini_write_string("multiplayer", "ChatKey", had_key ? before : NULL);
}

int main(void)
{
    overlay_model_set_tab(OVERLAY_TAB_OPENPHANTOM);
    overlay_model_toggle_group((uint32_t)OVERLAY_GROUP_OPENPHANTOM_CONTROLS);
    overlay_model_toggle_group((uint32_t)OVERLAY_GROUP_OPENPHANTOM_MULTIPLAYER);
    overlay_model_rebuild();
    test_the_hold_rows();
    test_another_row_cannot_take_the_key();
    return ut_summary("the original movement's two rows");
}
