/* original_hold_rule.c: see original_hold_rule.h. */
#include "original_hold_rule.h"

#include "common/pad_buttons.h"

#include <windows.h>

#include <stddef.h>

/* The game's numbers for the buttons of joystick 0 start here. */
#define JOYSTICK_BUTTON_BASE 0x100

/* DirectInput's number for a key is its scan code, with the top bit set for an extended key.
 * Windows marks an extended key in its answer except for the arrows and the six keys above them,
 * where it gives the numeric pad's number instead. */
static int32_t key_control(int32_t key)
{
    const UINT scan     = (key == 0) ? 0u : MapVirtualKeyA((UINT)key, MAPVK_VK_TO_VSC_EX);
    const bool extended = (scan & 0xFF00u) == 0xE000u || (key >= VK_PRIOR && key <= VK_DOWN) ||
                          key == VK_INSERT || key == VK_DELETE;

    if ((scan & 0x7Fu) == 0u) {
        return ORIGINAL_HOLD_NO_CONTROL;
    }
    return (int32_t)((scan & 0x7Fu) | (extended ? 0x80u : 0u));
}

/* The order Windows reports an XInput pad's buttons in through the joystick calls the game makes.
 * The D-pad is not among them: it arrives as the hat. */
static int32_t button_control(uint32_t buttons)
{
    static const uint32_t ORDER[] = {
        PAD_BUTTON_A, PAD_BUTTON_B, PAD_BUTTON_X, PAD_BUTTON_Y,
        PAD_BUTTON_LEFT_SHOULDER, PAD_BUTTON_RIGHT_SHOULDER, PAD_BUTTON_BACK, PAD_BUTTON_START,
        PAD_BUTTON_LEFT_THUMB, PAD_BUTTON_RIGHT_THUMB
    };
    size_t i;

    for (i = 0; i < sizeof ORDER / sizeof ORDER[0]; ++i) {
        if (buttons == ORDER[i]) {
            return JOYSTICK_BUTTON_BASE + (int32_t)i;
        }
    }
    return ORIGINAL_HOLD_NO_CONTROL;
}

void original_hold_rule_set(original_hold_rule_t *rule, int32_t key, uint32_t buttons)
{
    rule->key            = (key > 0 && key <= 0xFF) ? key : 0;
    rule->buttons        = buttons;
    rule->key_control    = key_control(rule->key);
    rule->button_control = button_control(buttons);
}

bool original_hold_rule_down(const original_hold_rule_t *rule, bool live, bool key_down,
                             uint32_t buttons_down)
{
    if (!live) {
        return false;
    }
    return (rule->key != 0 && key_down) ||
           (rule->buttons != 0u && (buttons_down & rule->buttons) == rule->buttons);
}

bool original_hold_rule_keeps(const original_hold_rule_t *rule, bool live, bool pad_seen,
                              uint32_t control)
{
    if (!live || control > 0xFFFFu) {
        return false;
    }
    return (int32_t)control == rule->key_control ||
           (pad_seen && (int32_t)control == rule->button_control);
}
