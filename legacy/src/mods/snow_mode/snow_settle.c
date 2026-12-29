/* snow_settle.c: see snow_settle.h.
 *
 * The level start signal is module_broadcast (0x0046F3C3) with message 5, which every module
 * hears when a level begins. Two calls make it, and the patterns below match once each in the
 * retail image:
 *
 *   0x0043ED0E  campaign_run: a new game, the next level, a restart and the level selection
 *     C7 85 78 FF FF FF 01 00 00 00   mov [ebp-0x88],1
 *     6A 05 6A 00 E8 <rel32>          module_broadcast(0, 5)           (call at +0x0E)
 *     83 C4 08 6A 00 68 00 00 00 3F
 *   0x0043FA82  every save load
 *     B8 01 00 00 00 EB 18
 *     6A 05 6A 00 E8 <rel32>          module_broadcast(0, 5)           (call at +0x0B)
 *     83 C4 08 C7 05 <cell> 02 00 00 00
 * Both are cdecl with two arguments, `add esp,8` after each. The redirect calls the original and
 * returns its result; it adds a count of level starts and puts the snow's footprints out until the
 * new level has been judged.
 */
#include "snow_settle.h"

#include "snow_footprints.h"
#include "snow_rules.h"

#include "common/logging.h"
#include "common/patch.h"
#include "common/signature.h"

#include <stddef.h>
#include <stdint.h>

#define X 0x00

static const uint8_t SIG_LEVEL_RUN[] = {
    0xC7, 0x85, 0x78, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x00, 0x00, 0x6A, 0x05, 0x6A, 0x00,
    0xE8, X, X, X, X, 0x83, 0xC4, 0x08, 0x6A, 0x00, 0x68, 0x00, 0x00, 0x00, 0x3F
};
static const uint8_t MSK_LEVEL_RUN[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
#define LEVEL_RUN_CALL 0x0Eu
SIGNATURE_REDIRECTED_CALL(SIG_LEVEL_RUN, LEVEL_RUN_CALL);

static const uint8_t SIG_LEVEL_LOAD[] = {
    0xB8, 0x01, 0x00, 0x00, 0x00, 0xEB, 0x18, 0x6A, 0x05, 0x6A, 0x00, 0xE8, X, X, X, X,
    0x83, 0xC4, 0x08, 0xC7, 0x05, X, X, X, X, 0x02, 0x00, 0x00, 0x00
};
static const uint8_t MSK_LEVEL_LOAD[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF
};
#define LEVEL_LOAD_CALL 0x0Bu
SIGNATURE_REDIRECTED_CALL(SIG_LEVEL_LOAD, LEVEL_LOAD_CALL);

#undef X

_Static_assert(sizeof SIG_LEVEL_RUN == sizeof MSK_LEVEL_RUN, "mask length");
_Static_assert(sizeof SIG_LEVEL_LOAD == sizeof MSK_LEVEL_LOAD, "mask length");

typedef int32_t (__cdecl *broadcast_fn_t)(int32_t module, int32_t message);

static struct {
    uintptr_t      calls[2];
    uintptr_t      target;
    broadcast_fn_t original;
    bool           active;
    bool           said_inactive;
    uint32_t       levels;        /* level starts heard */
    uint32_t       levels_seen;   /* ... as of the clock's last start */
    float          seconds;
} settle;

static int32_t __cdecl level_broadcast(int32_t module, int32_t message)
{
    int32_t result = settle.original(module, message);

    ++settle.levels;
    snow_footprints_level_start();
    return result;
}

bool snow_settle_resolve(void)
{
    uintptr_t run = signature_find_unique(SIG_LEVEL_RUN, MSK_LEVEL_RUN, sizeof SIG_LEVEL_RUN);
    uintptr_t load = signature_find_unique(SIG_LEVEL_LOAD, MSK_LEVEL_LOAD,
                                           sizeof SIG_LEVEL_LOAD);
    uintptr_t run_target = 0;
    uintptr_t load_target = 0;

    if (run == 0 || load == 0 ||
        !patch_read_call_target(run + LEVEL_RUN_CALL, &run_target) ||
        !patch_read_call_target(load + LEVEL_LOAD_CALL, &load_target) ||
        run_target != load_target) {
        log_warning("settle: the two level start calls did not resolve to one broadcast "
                    "(%08X, %08X), so Settle has no effect", (unsigned)run, (unsigned)load);
        return false;
    }
    settle.calls[0] = run + LEVEL_RUN_CALL;
    settle.calls[1] = load + LEVEL_LOAD_CALL;
    settle.target   = run_target;
    settle.original = (broadcast_fn_t)run_target;
    return true;
}

uintptr_t snow_settle_call(uint32_t which)
{
    return (which < 2u) ? settle.calls[which] : 0u;
}

uintptr_t snow_settle_target(void)
{
    return settle.target;
}

const void *snow_settle_hook(void)
{
    return (const void *)level_broadcast;
}

void snow_settle_activate(void)
{
    settle.active = true;
    log_info("settle installed: the level start calls at %08X and %08X go through snow_mode "
             "(module_broadcast %08X)", (unsigned)settle.calls[0], (unsigned)settle.calls[1],
             (unsigned)settle.target);
}

uint32_t snow_settle_levels(void)
{
    return settle.levels;
}

void snow_settle_restart(void)
{
    settle.seconds     = 0.0f;
    settle.levels_seen = settle.levels;
}

void snow_settle_tick(float seconds)
{
    if (settle.levels != settle.levels_seen) {
        snow_settle_restart();
    }
    if (seconds > 0.0f) {
        settle.seconds += seconds;
    }
}

static float factor(bool on, float span)
{
    if (!on) {
        return 1.0f;
    }
    if (!settle.active) {
        if (!settle.said_inactive) {
            settle.said_inactive = true;
            log_warning("Settle=1 has no effect: the level start calls or the falling snow did "
                        "not install, so the snow is drawn settled");
        }
        return 1.0f;
    }
    return snow_ramp(settle.seconds, span);
}

float snow_settle_floor_factor(bool on)
{
    return factor(on, SNOW_SETTLE_FLOOR_SECONDS);
}

float snow_settle_flake_factor(bool on)
{
    return factor(on, SNOW_SETTLE_FLAKE_SECONDS);
}
