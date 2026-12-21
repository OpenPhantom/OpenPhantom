/* sleigh_pilot.c: see sleigh_pilot.h. */
#include "sleigh_pilot.h"

#include "santa_sleighs.h"

#include "common/ini.h"
#include "common/logging.h"
#include "common/pad_buttons.h"
#include "common/stick.h"

#include <windows.h>
#include <xinput.h>

#include <stdint.h>
#include <string.h>

#define PAD_SECTION      "controller_input"   /* its slot, deadzone and trigger threshold */
#define PAD_SLOTS        4
#define DEADZONE         0.24f
#define TRIGGER_FROM     40u                  /* of 255 */
#define ROLL_FROM        30                   /* that DLL's own default threshold */
#define PAD_AGAIN        2000u                /* milliseconds; asking an empty slot is slow */
#define KEY_STANDARD     'B'
#define BUTTON_STANDARD  "Y"

/* With no look at the buttons for this long, one that is down was pressed for something else. */
#define LOOKED_AWAY      250u                 /* milliseconds */

static struct {
    int32_t         key;
    uint32_t        button;
    bool            flipped;
    int32_t         slot;
    float           deadzone;
    int32_t         roll_from;

    XINPUT_GAMEPAD  pad;                      /* all zero when none answers */
    uint64_t        pad_asked;
    bool            pad_there;
    bool            pad_found;                /* said in the log */

    bool            down;
    uint64_t        looked;
    bool            run_let_go;
    bool            jump_let_go;
} pilot = { .key = KEY_STANDARD, .button = PAD_BUTTON_Y, .deadzone = DEADZONE,
            .roll_from = ROLL_FROM };

void sleigh_pilot_settings(void)
{
    char words[32];

    pilot.key = ini_read_int(SLEIGH_SECTION, "RideKey", KEY_STANDARD);
    (void)ini_read_string(SLEIGH_SECTION, "RideButton", BUTTON_STANDARD, words, sizeof words);
    pilot.button = pad_buttons_named(words);
    pilot.flipped = ini_read_bool(SLEIGH_SECTION, "FlipUpDown", false);
    pilot.slot = ini_read_int(PAD_SECTION, "ControllerIndex", 0);
    if (pilot.slot < 0 || pilot.slot >= PAD_SLOTS) {
        pilot.slot = 0;
    }
    pilot.deadzone = ini_read_float(PAD_SECTION, "Deadzone", DEADZONE);
    if (!(pilot.deadzone >= 0.0f && pilot.deadzone < 1.0f)) {
        pilot.deadzone = DEADZONE;
    }
    pilot.roll_from = ini_read_int(PAD_SECTION, "TriggerThreshold", ROLL_FROM);
}

static bool in_front(void)
{
    DWORD owner = 0;

    (void)GetWindowThreadProcessId(GetForegroundWindow(), &owner);
    return owner == GetCurrentProcessId();
}

static void read_pad(uint64_t now)
{
    XINPUT_STATE state;

    memset(&state, 0, sizeof state);
    if (!pilot.pad_there && pilot.pad_asked != 0u && now - pilot.pad_asked < PAD_AGAIN) {
        return;
    }
    pilot.pad_asked = now;
    pilot.pad_there = XInputGetState((DWORD)pilot.slot, &state) == ERROR_SUCCESS;
    if (pilot.pad_there) {
        pilot.pad = state.Gamepad;
    } else {
        memset(&pilot.pad, 0, sizeof pilot.pad);
    }
    if (pilot.pad_there && !pilot.pad_found) {
        pilot.pad_found = true;
        log_info("a controller in slot %d can fly the sleigh", (int)pilot.slot);
    }
}

bool sleigh_pilot_pressed(void)
{
    uint64_t now = GetTickCount64();
    bool     before = pilot.down || now - pilot.looked > LOOKED_AWAY;

    pilot.looked = now;
    if (!in_front()) {
        memset(&pilot.pad, 0, sizeof pilot.pad);
        pilot.down = true;                      /* a press needs a look at it up first */
        return false;
    }
    read_pad(now);
    pilot.down = (pilot.key > 0 && pilot.key < 256 &&
                  (GetAsyncKeyState((int)pilot.key) & 0x8000) != 0) ||
                 (pilot.button != 0u && (pilot.pad.wButtons & pilot.button) == pilot.button);
    return pilot.down && !before;
}

void sleigh_pilot_gets_in(void)
{
    pilot.run_let_go = false;
    pilot.jump_let_go = false;
}

/* The engine answers for the key, for a button of its own controls screen, and for a stick pushed
 * far enough to run. The last answer of that stick stays while the sleigh flies, so nothing
 * counts until it was once not held. */
static bool held(const ride_sites_t *sites, int32_t action, bool *let_go)
{
    uint32_t time = 0;
    bool     down = sites->is_down(action, &time) != 0u;

    *let_go = *let_go || !down;
    return down && *let_go;
}

flight_wish_t sleigh_pilot_wish(const ride_sites_t *sites)
{
    flight_wish_t wish = { 0.0f, 0.0f, false, false };
    float         right = 0.0f;
    float         ahead = 0.0f;

    wish.faster = held(sites, ACTION_RUN, &pilot.run_let_go);
    wish.slower = held(sites, ACTION_JUMP, &pilot.jump_let_go);
    if (pilot.pad.bRightTrigger >= TRIGGER_FROM) {
        wish.faster = true;
    }
    if (pilot.pad.bLeftTrigger >= TRIGGER_FROM) {
        wish.slower = true;
    }
    /* The engine reads the stick too, with a deadzone of its own, so it is asked only while the
     * stick is at rest. */
    if (!stick_apply_radial_deadzone(pilot.pad.sThumbLX, pilot.pad.sThumbLY, pilot.deadzone,
                                     &right, &ahead)) {
        /* On foot a held trigger rolls the player: controller_input taps the arrow keys for it,
         * and those are the turn keys, so the axis says nothing while one is held. */
        right = ((int32_t)pilot.pad.bRightTrigger > pilot.roll_from ||
                 (int32_t)pilot.pad.bLeftTrigger > pilot.roll_from)
                    ? 0.0f
                    : -sites->read_axis(AXIS_TURN);
        ahead = sites->read_axis(AXIS_FORWARDS);
    }
    wish.turn = -right;
    wish.climb = pilot.flipped ? ahead : -ahead;
    return wish;
}
