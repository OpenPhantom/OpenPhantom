/* sinking_water.c: see sinking_water.h. */
#include "sinking_water.h"

#include "water_depth.h"

#include "common/ini.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/patch.h"
#include "common/signature.h"

#include <stddef.h>
#include <stdint.h>

#define SINKING_WATER_SECTION "ground_clip_fix"

#define X 0x00

/* --- 0x0044D300  the swim tick, from its test for a deadly floor -----------------------------
 *   81 E1 00 20 00 00 85 C9 74 0A E8 <rel32> E9 <rel32>
 *   8B 15 <player>             the player's record                                     (+0x16)
 *   81 C2 18 01 00 00 52       its position
 *   E8 <rel32>                 the surface's height above it, the call answered here   (+0x21)
 *   83 C4 04 D9 55 FC D8 25    kept, and the 0.72 taken off it */
static const uint8_t SIG_SWIM[] = {
    0x81, 0xE1, 0x00, 0x20, 0x00, 0x00, 0x85, 0xC9, 0x74, 0x0A, 0xE8, X, X, X, X,
    0xE9, X, X, X, X, 0x8B, 0x15, X, X, X, X, 0x81, 0xC2, 0x18, 0x01, 0x00, 0x00, 0x52,
    0xE8, X, X, X, X, 0x83, 0xC4, 0x04, 0xD9, 0x55, 0xFC, 0xD8, 0x25
};
static const uint8_t MSK_SWIM[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
#undef X

_Static_assert(sizeof SIG_SWIM == sizeof MSK_SWIM, "mask length");
#define SWIM_PLAYER_OPERAND 0x16u
#define SWIM_SURFACE_CALL   0x21u
SIGNATURE_REDIRECTED_CALL(SIG_SWIM, SWIM_SURFACE_CALL);

/* In the player's record: the height of the floor under the feet, measured from them, as the last
 * step's probe left it, and the polygon it found, 0 for none. */
#define PLAYER_FLOOR_HEIGHT 0x2CCu
#define PLAYER_FLOOR_FACE   0x2E0u

typedef float(__cdecl *surface_height_fn_t)(const float *at);

static struct {
    surface_height_fn_t      surface_height;
    const volatile uint32_t *player;
    uint32_t                 stands;
} water;

static float __cdecl hook_surface_height(const float *at)
{
    const float     surface = water.surface_height(at);
    const uintptr_t player = *water.player;             /* the caller has just read through it */
    const float     floor = *(const volatile float *)(player + PLAYER_FLOOR_HEIGHT);
    float           answer;

    if (*(const volatile uint32_t *)(player + PLAYER_FLOOR_FACE) == 0u) {
        return surface;
    }
    answer = water_depth_surface(surface, floor);
    if (answer != surface) {
        ++water.stands;
        log_info("the water is down to %.2f over the floor, so the swimmer stands on it (%u this "
                 "session)", (double)(surface - floor), (unsigned)water.stands);
    }
    return answer;
}

bool sinking_water_install(void)
{
    uintptr_t site;
    uintptr_t surface_height = 0;
    uint32_t  player = 0;

    if (!ini_read_bool(SINKING_WATER_SECTION, "SinkingWater", true)) {
        log_info("SinkingWater=0, water that is let out of a pool takes a swimmer down with it");
        return false;
    }
    site = signature_find_unique(SIG_SWIM, MSK_SWIM, sizeof SIG_SWIM);
    if (site == 0 ||
        !memory_read_image_cell(site + SWIM_PLAYER_OPERAND, sizeof(uint32_t), &player) ||
        !patch_read_call_target(site + SWIM_SURFACE_CALL, &surface_height)) {
        log_warning("the swim tick did not resolve (%08X), so water that is let out of a pool "
                    "takes a swimmer down with it", (unsigned)site);
        return false;
    }
    water.player = (const volatile uint32_t *)(uintptr_t)player;
    water.surface_height = (surface_height_fn_t)surface_height;
    if (patch_redirect_call(site + SWIM_SURFACE_CALL, (const void *)hook_surface_height) !=
        PATCH_RESULT_OK) {
        log_warning("the swim tick's call could not be redirected, so water that is let out of a "
                    "pool takes a swimmer down with it");
        return false;
    }
    log_info("a swimmer is put on the floor when the water sinks to it (the call at %08X)",
             (unsigned)(site + SWIM_SURFACE_CALL));
    return true;
}
