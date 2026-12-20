/* print_pool_repair.c: see print_pool_repair.h. */
#include "print_pool_repair.h"

#include "print_pool_tally.h"

#include "common/frame_hook.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/print_pool.h"
#include "common/signature.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define X 0x00

/* --- 0x0043F58B  render_prepareFrame hands the open level to two calls ------------------------
 *   8B 0D <g_level>          mov ecx,[0x008A0060]     (+0x02)
 *   51 E8 <rel32> 83 C4 04   push ecx / call 0x00404730 / add esp,4
 *   6A 00 8B 15 <cell>       push 0 / mov edx,[0x006F83E4]
 *   83 C2 08 52              add edx,8 / push edx
 *   A1 <g_level>             mov eax,[0x008A0060]     (+0x1C)
 *   50 E8                    push eax / call 0x004199B0
 * One match in the retail image. Both reads name the level, so the two operands must agree. */
static const uint8_t SIG_LEVEL[] = {
    0x8B, 0x0D, X, X, X, X, 0x51, 0xE8, X, X, X, X, 0x83, 0xC4, 0x04, 0x6A, 0x00, 0x8B, 0x15,
    X, X, X, X, 0x83, 0xC2, 0x08, 0x52, 0xA1, X, X, X, X, 0x50, 0xE8
};
static const uint8_t MSK_LEVEL[] = {
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_LEVEL == sizeof MSK_LEVEL, "mask length");
#define LEVEL_OPERAND_FIRST  0x02u
#define LEVEL_OPERAND_SECOND 0x1Cu

#undef X

/* --- The level's clock, +0x54 of the world record -----------------------------------------------
 * bapworld_alloc (0x0041CBBF) zeroes the 0xCDC byte record with `rep stosd` and writes +0x54 = 0
 * again; bapmap_setWorldClock (0x0041F0C9) stores its argument there (`mov [ecx+0x54],edx` at
 * 0x0041F107) once a substep, and that argument is the simulation time the task manager sets back
 * to 0 when a level begins (0x00475621, 0x0047562B). So it counts up from 0 through one level. */
#define LEVEL_CLOCK 0x54u

static struct {
    uint8_t           *pool;
    uintptr_t          level_cell;
    print_pool_tally_t tally;
} repair;

static void sweep_frame(void)
{
    uint32_t freed = print_pool_sweep(repair.pool, PRINT_POOL_SLOTS, PRINT_POOL_STRIDE);
    uint32_t level = 0;
    float    clock = 0.0f;
    uint32_t ended = 0;

    if (!memory_try_read_u32(repair.level_cell, &level) ||
        (level != 0u && !memory_try_read(level + LEVEL_CLOCK, &clock, sizeof clock))) {
        return;
    }
    if (print_pool_tally_step(&repair.tally, level, clock, freed, &ended) && ended > 0u) {
        log_info("freed %u ground print slots in the level just ended that the engine would "
                 "never have freed", (unsigned)ended);
    }
}

static uintptr_t resolve_level_cell(void)
{
    uintptr_t site = signature_find_unique(SIG_LEVEL, MSK_LEVEL, sizeof SIG_LEVEL);
    uint32_t  first = 0;
    uint32_t  second = 0;

    if (site == 0 ||
        !memory_read_image_cell(site + LEVEL_OPERAND_FIRST, sizeof(uint32_t), &first) ||
        !memory_read_image_cell(site + LEVEL_OPERAND_SECOND, sizeof(uint32_t), &second) ||
        first != second) {
        return 0;
    }
    return (uintptr_t)first;
}

bool print_pool_repair_install(void)
{
    repair.pool = print_pool_resolve();
    repair.level_cell = resolve_level_cell();
    if (repair.pool == NULL || repair.level_cell == 0) {
        log_warning("the print pool (fxprint_tick, 0x0043A454) or the level pointer "
                    "(render_prepareFrame, 0x0043F58B) did not resolve, so after about 256 "
                    "prints in a level no print appears until the next one, as the engine shipped");
        return false;
    }
    if (!frame_hook_add(sweep_frame)) {
        log_warning("the frame hook did not install, so the print pool is not swept and fills "
                    "as the engine shipped");
        return false;
    }
    log_info("the print pool at %08X is swept once a frame for the static prints the engine "
             "never frees (level pointer at %08X); the count is said once per level",
             (unsigned)(uintptr_t)repair.pool, (unsigned)repair.level_cell);
    return true;
}
