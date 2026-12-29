/* focus_pause.c: see focus_pause.h. */
#include "focus_pause.h"

#include "play_frame.h"
#include "play_values.h"
#include "sim_pause.h"

#include "common/logging.h"
#include "common/platform.h"
#include "common/signature.h"

#include <stddef.h>

#define X 0x00   /* a masked byte in the patterns below */

/* --- 0x00417477 and 0x004174EF  stop every sound, and start again those that were stopped --------
 * Twelve channels of 0x80 bytes each. The first stops the ones marked as sounding and marks them
 * stopped, the second starts those and takes the mark off, so the second without the first does
 * nothing. The two differ in the mark they ask for and in what they do to it. */
#define CHANNEL_WALK                                                                              \
    0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0xC7, 0x45, 0xFC, 0x00, 0x00, 0x00, 0x00, 0xEB, 0x09,     \
    0x8B, 0x45, 0xFC, 0x83, 0xC0, 0x01, 0x89, 0x45, 0xFC, 0x83, 0x7D, 0xFC, 0x0C, 0x7D, 0x56,     \
    0x8B, 0x4D, 0xFC, 0xC1, 0xE1, 0x07, 0x81, 0xC1, X, X, X, X, 0x89, 0x4D, 0xF8, 0x8B, 0x55,     \
    0xF8, 0x8B, 0x42, 0x10, 0x25, 0x00, 0x00
#define CHANNEL_WALK_MASK                                                                         \
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,     \
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,     \
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,     \
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
static const uint8_t SIG_STOP[] = {
    CHANNEL_WALK, 0x02, 0x00, 0x85, 0xC0, 0x74, 0x36, 0x8B, 0x4D, 0xF8, 0x8B, 0x51, 0x10, 0x81,
    0xCA, 0x00, 0x00, 0x04, 0x00
};
static const uint8_t SIG_START[] = {
    CHANNEL_WALK, 0x04, 0x00, 0x85, 0xC0, 0x74, 0x36, 0x8B, 0x4D, 0xF8, 0x8B, 0x51, 0x10, 0x81,
    0xE2, 0xFF, 0xFF, 0xFB, 0xFF
};
static const uint8_t MSK_WALK[] = {
    CHANNEL_WALK_MASK, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_STOP == sizeof MSK_WALK && sizeof SIG_START == sizeof MSK_WALK,
               "mask length");

#undef X

typedef void (__cdecl *sounds_fn_t)(void);

enum { SITE_STOP, SITE_START, SITE_COUNT };

static signature_t sites[SITE_COUNT] = {
    SIGNATURE_ENTRY_MASKED("stop every sound", SIG_STOP, MSK_WALK),
    SIGNATURE_ENTRY_MASKED("start them again", SIG_START, MSK_WALK)
};

static struct {
    bool                available;
    sounds_fn_t         stop;
    sounds_fn_t         start;
    focus_pause_state_t state;
} focus;

bool focus_pause_decide(focus_pause_state_t *state, bool wanted, bool ours, bool runs,
                        uint32_t now_ms)
{
    if (!wanted || ours) {
        state->away = false;
        state->held = false;
        return false;
    }
    if (!state->away) {
        state->away  = true;
        state->since = now_ms;
    }
    /* Once held it is this that stops the game, so `runs` is only asked before that. */
    if (!state->held && runs && now_ms - state->since >= FOCUS_PAUSE_AFTER_MS) {
        state->held = true;
    }
    return state->held;
}

void focus_pause_tick(uint32_t now_ms)
{
    bool before = focus.state.held;
    bool held;

    if (!focus.available) {
        return;
    }
    held = focus_pause_decide(&focus.state,
                              play_switch_get(PLAY_PAUSE_AWAY) && !play_in_session(),
                              platform_foreground_is_ours(), play_frame_game_runs(), now_ms);
    if (held == before) {
        return;
    }
    sim_pause_hold(SIM_PAUSE_FOCUS, held);
    if (focus.stop != NULL) {
        if (held) {
            focus.stop();
        } else {
            focus.start();
        }
    }
    log_info("the game %s: %s", held ? "waits" : "goes on",
             held ? "another window has the keyboard" : "it has the keyboard again");
}

void focus_pause_install(void)
{
    if (!sim_pause_is_available() || !play_frame_is_available()) {
        log_warning("the engine's pause flag did not resolve, so the game cannot wait while "
                    "another window has the keyboard");
        return;
    }
    focus.available = true;
    if (signature_resolve_table(sites, SITE_COUNT) == SITE_COUNT) {
        focus.stop  = (sounds_fn_t)sites[SITE_STOP].address;
        focus.start = (sounds_fn_t)sites[SITE_START].address;
    } else {
        log_warning("the engine's sound pause did not resolve, so sounds play on while the game "
                    "waits for its window");
    }
}

bool focus_pause_is_available(void)
{
    return focus.available;
}
