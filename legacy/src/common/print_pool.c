/* print_pool.c: see print_pool.h. */
#include "print_pool.h"

#include "memory.h"
#include "signature.h"

#include <stddef.h>
#include <string.h>

#define X 0x00

/* --- 0x0043A454  fxprint_tick's walk, past its six byte prologue -------------------------------
 *   C7 45 F8 00 00 00 00 C7 45 FC <pool>         the first slot              (+0x0A)
 *   EB 12 8B 45 F8 83 C0 01 89 45 F8 8B 4D FC 83 C1 48 89 4D FC   0x48 a slot
 *   81 7D F8 00 01 00 00                         0x100 slots
 * One match in the retail image. */
static const uint8_t SIG_TICK[] = {
    0xC7, 0x45, 0xF8, 0x00, 0x00, 0x00, 0x00, 0xC7, 0x45, 0xFC, X, X, X, X, 0xEB, 0x12,
    0x8B, 0x45, 0xF8, 0x83, 0xC0, 0x01, 0x89, 0x45, 0xF8, 0x8B, 0x4D, 0xFC, 0x83, 0xC1, 0x48,
    0x89, 0x4D, 0xFC, 0x81, 0x7D, 0xF8, 0x00, 0x01, 0x00, 0x00
};
static const uint8_t MSK_TICK[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_TICK == sizeof MSK_TICK, "mask length");
_Static_assert(PRINT_POOL_STRIDE == 0x48u && PRINT_POOL_SLOTS == 0x100u,
               "the pool's stride and size are the literals the tick pattern matches");
#define POOL_OPERAND 0x0Au

#undef X

bool print_pool_slot_forgotten(uint32_t in_use, uint32_t dynamic, float last_draw)
{
    /* last_draw != 0 is the tick's own test at 0x0043A4B6, which treats exactly 0 as "never
     * projected"; a NaN there is not 0 and counts as projected, as it does for the tick. */
    return in_use != 0u && dynamic == 0u && last_draw != 0.0f;
}

uint32_t print_pool_sweep(uint8_t *pool, uint32_t slots, uint32_t stride)
{
    uint32_t freed = 0;
    uint32_t i;

    if (pool == NULL || stride < PRINT_POOL_LAST_DRAW + sizeof(float)) {
        return 0u;
    }
    for (i = 0; i < slots; ++i) {
        uint8_t  *slot = pool + (size_t)i * stride;
        uint32_t  in_use;
        uint32_t  dynamic;
        float     last_draw;

        memcpy(&in_use, slot + PRINT_POOL_IN_USE, sizeof in_use);
        memcpy(&dynamic, slot + PRINT_POOL_DYNAMIC, sizeof dynamic);
        memcpy(&last_draw, slot + PRINT_POOL_LAST_DRAW, sizeof last_draw);
        if (print_pool_slot_forgotten(in_use, dynamic, last_draw)) {
            const uint32_t zero = 0u;

            memcpy(slot + PRINT_POOL_IN_USE, &zero, sizeof zero);
            ++freed;
        }
    }
    return freed;
}

uint8_t *print_pool_resolve(void)
{
    uintptr_t tick = signature_find_unique(SIG_TICK, MSK_TICK, sizeof SIG_TICK);
    uint32_t  pool = 0;

    if (tick == 0 || !memory_read_image_cell(tick + POOL_OPERAND,
                                             PRINT_POOL_SLOTS * PRINT_POOL_STRIDE, &pool)) {
        return NULL;
    }
    return (uint8_t *)(uintptr_t)pool;
}
