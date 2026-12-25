/* original_hold_row.c: see original_hold_row.h. */
#include "original_hold_row.h"

#include "chat_key_row.h"
#include "free_look_row.h"
#include "overlay_notice.h"
#include "quick_load.h"
#include "spawn_keys.h"
#include "strafe_row.h"

#include "common/ini.h"
#include "common/pad_buttons.h"

#include <stddef.h>
#include <string.h>

#define INPUT_SECTION   "enhanced_input"
#define KEY_NAME        "OriginalMovementKey"
#define BUTTON_NAME     "OriginalMovementButton"

/* The shipped defaults of enhanced_input, and the two stay in step. */
#define KEY_STANDARD    0x43            /* C */
#define BUTTON_STANDARD "LB"

/* The D-pad walks, View opens this panel and Menu pauses, so none of them is offered. */
static const char *const BUTTONS[] = { "LB", "RB", "LS", "RS", "A", "B", "X", "Y", "none" };
#define BUTTON_COUNT (sizeof BUTTONS / sizeof BUTTONS[0])

int32_t original_hold_row_key(void)
{
    const int32_t key = ini_read_int(INPUT_SECTION, KEY_NAME, KEY_STANDARD);

    return (key > 0 && key <= 0xFF) ? key : 0;
}

bool original_hold_row_bind(int32_t virtual_key)
{
    /* The placement key's list is the one with everything on it: the panel's own keys, the
     * camera's, the other placement key, and Shift, Ctrl and Alt, which are run, attack and the
     * side step. */
    if (virtual_key != 0 &&
        (spawn_keys_refused(SPAWN_KEY_PLACE, virtual_key) ||
         spawn_keys_is(SPAWN_KEY_PLACE, virtual_key) || quick_load_key_is(virtual_key) ||
         chat_key_row_get() == virtual_key)) {
        overlay_notice_say("Refused: that key already does something else");
        return false;
    }
    if (!ini_write_int(INPUT_SECTION, KEY_NAME, virtual_key)) {
        overlay_notice_say("That key could not be saved to the settings file");
        return false;
    }
    return true;
}

bool original_hold_row_key_is(int32_t virtual_key)
{
    return virtual_key != 0 && virtual_key == original_hold_row_key() &&
           (free_look_row_get() || strafe_row_get());
}

const char *original_hold_row_button(void)
{
    static char words[16];

    (void)ini_read_string(INPUT_SECTION, BUTTON_NAME, BUTTON_STANDARD, words, sizeof words);
    return pad_buttons_named(words) != 0u ? words : BUTTONS[BUTTON_COUNT - 1u];
}

bool original_hold_row_next_button(void)
{
    const char *now = original_hold_row_button();
    size_t      next = 0u;              /* a chord from the file starts the list again */
    size_t      i;

    for (i = 0; i < BUTTON_COUNT; ++i) {
        if (_stricmp(now, BUTTONS[i]) == 0) {
            next = (i + 1u) % BUTTON_COUNT;
            break;
        }
    }
    return ini_write_string(INPUT_SECTION, BUTTON_NAME, BUTTONS[next]);
}
