/* original_hold.c: see original_hold.h. The decisions are original_hold_rule.c's. */
#include "original_hold.h"

#include "camera_follow.h"
#include "free_look.h"
#include "input_config.h"
#include "input_foreground.h"
#include "input_gate.h"
#include "input_mode.h"
#include "original_hold_rule.h"
#include "pad_stick.h"

#include "common/detour.h"
#include "common/frame_hook.h"
#include "common/ini.h"
#include "common/logging.h"
#include "common/pad_buttons.h"
#include "common/signature.h"

#include <windows.h>

#define INPUT_SECTION   "enhanced_input"
#define KEY_STANDARD    0x43            /* C, which the game binds to nothing */
#define BUTTON_STANDARD "LB"

/* --- 0x0048D5DF  stdControl_readButton(control, presses) -------------------------------------- *
 *   55 8B EC              push ebp / mov ebp,esp
 *   83 3D <acquired> 00   cmp  dword ptr [g_acquired], 0
 *   75 13                 jne  +0x13
 *   83 7D 0C 00           cmp  dword ptr [ebp+0xC], 0
 *   74 09                 je   +9
 *   8B 45 0C              mov  eax,[ebp+0xC]
 *   C7 00 00000000        mov  dword ptr [eax], 0
 *   33 C0                 xor  eax,eax
 *   EB                    jmp  the exit
 *
 * One absolute operand, masked; one match in the retail image. The first instruction boundary past
 * five bytes is ten, and nothing in those ten is relative. Every digital question the game asks
 * about a key or a pad button ends here: whether it is down, how long it was held, and which one
 * is being pressed on the controls screen. */
static const uint8_t SIG_READ_BUTTON[] = {
    0x55, 0x8B, 0xEC,
    0x83, 0x3D, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x75, 0x13,
    0x83, 0x7D, 0x0C, 0x00,
    0x74, 0x09,
    0x8B, 0x45, 0x0C,
    0xC7, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x33, 0xC0,
    0xEB
};
static const uint8_t MSK_READ_BUTTON[] = {
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0xFF,
    0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF,
    0xFF
};
_Static_assert(sizeof SIG_READ_BUTTON == sizeof MSK_READ_BUTTON,
               "the button reader's pattern and its mask are different lengths");
#define READ_BUTTON_PROLOGUE 10u

typedef int32_t (__cdecl *read_button_fn_t)(uint32_t control, int32_t *presses);

static struct {
    original_hold_rule_t rule;
    detour_t             read_button;
    bool                 live;       /* the scheme is on and the player is being moved */
    bool                 pad_seen;
    bool                 down;
    bool                 logged_down;
} hold;

bool original_hold_is_down(void)
{
    return hold.down;
}

/* The presses are left alone: the original ADDS this frame's to the caller's count, so a control
 * that was not touched leaves the count as it was. */
static int32_t __cdecl hook_read_button(uint32_t control, int32_t *presses)
{
    if (original_hold_rule_keeps(&hold.rule, hold.live, hold.pad_seen, control)) {
        return 0;
    }
    return ((read_button_fn_t)hold.read_button.original)(control, presses);
}

/* Something for the hold to take away: with both off the movement is the game's own already. */
static bool scheme_is_on(void)
{
    return input_config()->strafe || free_look_is_enabled();
}

static void change_to(bool down)
{
    hold.down = down;
    if (down) {
        free_look_let_go();
        if (!hold.logged_down) {
            hold.logged_down = true;
            log_info("the original movement is in force while its key or button is held. Reported "
                     "once");
        }
        return;
    }
    /* Free look takes the camera back from its live angle by itself. The follow sets its angle
     * outright from an offset of its own, so it is handed the one the camera stands at. */
    camera_follow_resume(free_look_live_offset());
}

static void on_frame(void)
{
    uint32_t buttons = 0u;
    bool     key_down;
    bool     down;

    hold.live = scheme_is_on() && input_gate_is_open() && input_mode_is_gameplay() &&
                input_foreground_is_ours();
    hold.pad_seen = hold.live && hold.rule.buttons != 0u && pad_stick_read_buttons(&buttons);
    key_down = hold.live && hold.rule.key != 0 &&
               (GetAsyncKeyState((int)hold.rule.key) & 0x8000) != 0;

    down = original_hold_rule_down(&hold.rule, hold.live, key_down, buttons);
    if (down != hold.down) {
        change_to(down);
    }
}

void original_hold_refresh(void)
{
    char     words[32];
    int32_t  key = ini_read_int(INPUT_SECTION, "OriginalMovementKey", KEY_STANDARD);
    uint32_t buttons;

    (void)ini_read_string(INPUT_SECTION, "OriginalMovementButton", BUTTON_STANDARD, words,
                          sizeof words);
    buttons = pad_buttons_named(words);
    if (key == hold.rule.key && buttons == hold.rule.buttons) {
        return;
    }
    original_hold_rule_set(&hold.rule, key, buttons);
    log_info("hold for the original movement: key code %d, pad button \"%s\"", (int)hold.rule.key,
             buttons != 0u ? words : "none");
}

void original_hold_install(void)
{
    uintptr_t site;

    original_hold_refresh();
    if (!frame_hook_add(on_frame)) {
        log_warning("no per-frame hook, so holding a key for the original movement does nothing");
        return;
    }
    site = signature_find_detour_target(SIG_READ_BUTTON, MSK_READ_BUTTON, sizeof SIG_READ_BUTTON,
                                        READ_BUTTON_PROLOGUE);
    if (site == 0 || !detour_install(&hold.read_button, site, (const void *)hook_read_button,
                                     READ_BUTTON_PROLOGUE)) {
        log_warning("the game's button reader was not found, so the key and the button held for "
                    "the original movement also do whatever the game has on them. The shipped "
                    "bindings have the side step on the left bumper");
    }
}
