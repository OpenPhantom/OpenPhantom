/* level_clock.c: see level_clock.h. */
#include "common/level_clock.h"

#include "common/frame_hook.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/numeric.h"
#include "common/signature.h"

#include <windows.h>

#include <stddef.h>
#include <stdint.h>

#define X 0x00   /* a masked byte in the pattern below */

/* --- 0x0043EA13  sys_frame steps the world only while neither flag is set --------------------
 *   83 3D <level frozen> 00 75 13 83 3D <not in gameplay> 00 75 0A 6A 00 E8   (+0x02, +0x0B) */
static const uint8_t SIG_FROZEN[] = {
    0x83, 0x3D, X, X, X, X, 0x00, 0x75, 0x13, 0x83, 0x3D, X, X, X, X, 0x00, 0x75, 0x0A,
    0x6A, 0x00, 0xE8
};
static const uint8_t MSK_FROZEN[] = {
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF
};
#define FROZEN_LEVEL    0x02u
#define FROZEN_GAMEPLAY 0x0Bu

#undef X

_Static_assert(sizeof SIG_FROZEN == sizeof MSK_FROZEN, "mask length");

static signature_t site[1] = {
    SIGNATURE_ENTRY_MASKED("world step flags", SIG_FROZEN, MSK_FROZEN)
};

static struct {
    bool                    tried;
    const volatile int32_t *level_frozen;
    const volatile int32_t *not_in_gameplay;
    const volatile float   *frame_delta;   /* g_frameDelta, seconds; NULL means the wall clock */
    ULONGLONG               last_tick;
} level;

static const volatile int32_t *flag_at(uint32_t offset)
{
    uint32_t cell = 0;

    if (site[0].address == 0 ||
        !memory_read_image_cell(site[0].address + offset, sizeof(int32_t), &cell)) {
        return NULL;
    }
    return (const volatile int32_t *)(uintptr_t)cell;
}

bool level_clock_resolve(void)
{
    if (!level.tried) {
        level.tried = true;
        (void)signature_resolve_table(site, 1u);
        level.level_frozen    = flag_at(FROZEN_LEVEL);
        level.not_in_gameplay = flag_at(FROZEN_GAMEPLAY);
    }
    return level.level_frozen != NULL && level.not_in_gameplay != NULL;
}

bool level_clock_use_frame_delta(void)
{
    uint32_t cell = 0;

    if (frame_hook_site() == 0 ||
        !memory_read_image_cell(frame_hook_site() + FRAME_HOOK_FRAME_DELTA_OPERAND_OFFSET,
                                sizeof(float), &cell)) {
        log_warning("g_frameDelta was not found, so the wall clock steps the picture");
        return false;
    }
    level.frame_delta = (const volatile float *)(uintptr_t)cell;
    log_info("the picture steps with g_frameDelta at %08X", (unsigned)cell);
    return true;
}

float level_clock_step(void)
{
    ULONGLONG now = GetTickCount64();
    float     seconds = (level.frame_delta != NULL)
                            ? *level.frame_delta
                            : (float)(now - level.last_tick) / 1000.0f;

    level.last_tick = now;
    if (level.level_frozen == NULL || level.not_in_gameplay == NULL ||
        *level.level_frozen != 0 || *level.not_in_gameplay != 0 ||
        !numeric_is_finite(seconds) || !(seconds > 0.0f)) {
        return 0.0f;
    }
    return (seconds > LEVEL_CLOCK_LONGEST_STEP) ? LEVEL_CLOCK_LONGEST_STEP : seconds;
}
