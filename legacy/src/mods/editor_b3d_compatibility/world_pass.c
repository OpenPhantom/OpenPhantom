/* world_pass.c: see world_pass.h. */
#include "world_pass.h"

#include "common/logging.h"
#include "common/patch.h"
#include "common/signature.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* --- 0x0041B0CC, the world pass's own render-state call --------------------------------------- *
 *
 *   0041B0BA  89 3D <cell>            mov [a world-pass global],edi
 *   0041B0C0  89 7C 24 40             three locals cleared
 *   0041B0C4  89 7C 24 3C
 *   0041B0C8  89 5C 24 2C
 *   0041B0CC  E8 <rel32>              call the render-state apply   <- the call redirected
 *   0041B0D1  8B 0D <cell>            and the per page loop begins
 *   0041B0D7  83 C4 04                the caller cleans its one argument, so cdecl
 *
 * The pattern ends AT the call's opcode and stops before the displacement, so it still matches
 * once the redirect has been written and resolving a second time cannot go wrong; the call sits
 * at the resolved site plus the pattern's length minus one. */
static const uint8_t SIG_WORLD_PASS[] = {
    0x89, 0x3D, 0x00, 0x00, 0x00, 0x00,              /* mov [a global],edi        */
    0x89, 0x7C, 0x24, 0x40,
    0x89, 0x7C, 0x24, 0x3C,
    0x89, 0x5C, 0x24, 0x2C,
    0xE8                                             /* the call, opcode only     */
};
static const uint8_t MSK_WORLD_PASS[] = {
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF
};
_Static_assert(sizeof SIG_WORLD_PASS == sizeof MSK_WORLD_PASS,
               "the world pass pattern and its mask are different lengths");
#define OFFSET_WORLD_PASS_CALL (sizeof SIG_WORLD_PASS - 1u)

/* The engine's own render-state apply: the world's state word in, its own answer out. */
typedef uint32_t(__cdecl *state_fn_t)(uint32_t flags);

static struct {
    uintptr_t       call;
    state_fn_t      original;
    world_pass_fn_t draw;
    bool            installed;
} pass;

/* Inside the seam. The sky is drawn first and the engine's own state call runs after it, so the
 * world takes its render state from the engine and not from whatever the pass left behind. */
static uint32_t __cdecl hook_world_pass(uint32_t flags)
{
    if (pass.draw != NULL) {
        pass.draw();
    }
    return pass.original(flags);
}

bool world_pass_install(world_pass_fn_t draw)
{
    uintptr_t pattern;
    uintptr_t target = 0;

    if (pass.installed) {
        return true;
    }
    pattern = signature_find_unique(SIG_WORLD_PASS, MSK_WORLD_PASS, sizeof SIG_WORLD_PASS);
    if (pattern == 0) {
        log_warning("the world pass did not resolve, so no sky can be drawn behind a level");
        return false;
    }
    pass.call = pattern + OFFSET_WORLD_PASS_CALL;
    if (!patch_read_call_target(pass.call, &target)) {
        log_warning("no usable call at %08X", (unsigned)pass.call);
        return false;
    }
    pass.original = (state_fn_t)target;
    pass.draw = draw;
    if (patch_redirect_call(pass.call, (const void *)&hook_world_pass) != PATCH_RESULT_OK) {
        log_error("redirecting the world pass at %08X failed, so no sky is drawn",
                  (unsigned)pass.call);
        pass.original = NULL;
        return false;
    }
    pass.installed = true;
    log_info("the world pass at %08X reaches %08X and now reaches this module first; with no sky "
             "to draw it goes straight on", (unsigned)pass.call, (unsigned)target);
    return true;
}
