/* play_frame.c: see play_frame.h. */
#include "play_frame.h"

#include "quick_load.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/patch.h"
#include "common/signature.h"

#include <stddef.h>
#include <stdint.h>

#define X 0x00   /* a masked byte in the patterns below */

/* --- 0x0043E9F2  the start of sys_frame ---------------------------------------------------------
 *   55 8B EC 51
 *   E8 <rel32>                     the wait, 0x00475B75                     (+0x04)
 *   A1 <view> 50 E8 <rel32> 83 C4 04   the camera is placed, 0x004181B9
 *   E8 <rel32> E8 <rel32>
 *   83 3D <frozen> 00 75 13        not 0 between levels                     (+0x21)
 *   83 3D <paused> 00 75 0A        not 0 while paused                       (+0x2A)
 *   6A 00 E8 <rel32> 83 C4 04      the simulation
 *   E8 <rel32> 83 3D <frozen> 00 75 13 8B 0D <delta> */
static const uint8_t SIG_FRAME[] = {
    0x55, 0x8B, 0xEC, 0x51, 0xE8, X, X, X, X, 0xA1, X, X, X, X, 0x50, 0xE8, X, X, X, X, 0x83,
    0xC4, 0x04, 0xE8, X, X, X, X, 0xE8, X, X, X, X, 0x83, 0x3D, X, X, X, X, 0x00, 0x75, 0x13,
    0x83, 0x3D, X, X, X, X, 0x00, 0x75, 0x0A, 0x6A, 0x00, 0xE8, X, X, X, X, 0x83, 0xC4, 0x04,
    0xE8, X, X, X, X, 0x83, 0x3D, X, X, X, X, 0x00, 0x75, 0x13, 0x8B, 0x0D, X, X, X, X
};
static const uint8_t MSK_FRAME[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF,
    0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF,
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0
};
_Static_assert(sizeof SIG_FRAME == sizeof MSK_FRAME, "mask length");
#define FRAME_WAIT_CALL   0x04u
#define FRAME_FROZEN      0x23u
#define FRAME_PAUSED      0x2Cu

#undef X

typedef void (__cdecl *wait_fn_t)(void);

static signature_t site_frame = SIGNATURE_ENTRY_MASKED("sys_frame", SIG_FRAME, MSK_FRAME);

static struct {
    bool                    waits;
    wait_fn_t               wait;
    const volatile int32_t *frozen;
    volatile int32_t       *paused;
} frame;

bool play_frame_game_runs(void)
{
    return frame.waits && *frame.frozen == 0 && *frame.paused == 0;
}

void play_frame_set_paused(bool paused)
{
    if (frame.waits) {
        *frame.paused = paused ? 1 : 0;
    }
}

static void __cdecl hook_wait(void)
{
    frame.wait();
    quick_load_frame();
}

void play_frame_install(void)
{
    uintptr_t site;
    uintptr_t target = 0u;
    uint32_t  frozen = 0u;
    uint32_t  paused = 0u;

    if (frame.waits) {
        return;
    }
    (void)signature_resolve_table(&site_frame, 1u);
    site = site_frame.address;
    if (site == 0u || !memory_read_image_cell(site + FRAME_FROZEN, sizeof frozen, &frozen) ||
        !memory_read_image_cell(site + FRAME_PAUSED, sizeof paused, &paused) ||
        !patch_read_call_target(site + FRAME_WAIT_CALL, &target)) {
        log_warning("the start of the engine's frame did not resolve, so the quick load and the "
                    "pause while another window is in front are unavailable");
        return;
    }
    frame.frozen = (const volatile int32_t *)(uintptr_t)frozen;
    frame.paused = (volatile int32_t *)(uintptr_t)paused;
    frame.wait   = (wait_fn_t)target;
    if (patch_redirect_call(site + FRAME_WAIT_CALL, (const void *)hook_wait) != PATCH_RESULT_OK) {
        log_warning("the wait at %08X was not redirected, so the quick load and the pause while "
                    "another window is in front are unavailable",
                    (unsigned)(site + FRAME_WAIT_CALL));
        return;
    }
    frame.waits = true;
    log_info("the engine's frame is taken at %08X", (unsigned)site);
}

bool play_frame_is_available(void)
{
    return frame.waits;
}
