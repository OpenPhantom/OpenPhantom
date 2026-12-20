/* print_pool.c: the ground print pool sweep, against the real module.
 *
 * The sweep writes into the engine's own print pool once a frame, from decal_fix for everyone and
 * from snow_mode while its footprints are on, so which slots it frees is the one thing here that
 * could take a print the engine still needs: only a slot the tick will never visit again, in use,
 * static and projected, may go. Two sweeps in one frame must free what one sweep frees.
 */
#include "unittest.h"

#include "common/print_pool.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static uint8_t pool[4u * PRINT_POOL_STRIDE];

static float not_a_number(void)
{
    uint32_t bits = 0x7FC00000u;
    float    value;

    memcpy(&value, &bits, sizeof value);
    return value;
}

static void set_slot(uint32_t index, uint32_t in_use, uint32_t dynamic, float last_draw)
{
    uint8_t *slot = pool + index * PRINT_POOL_STRIDE;

    memset(slot, 0xAB, PRINT_POOL_STRIDE);
    memcpy(slot + PRINT_POOL_IN_USE, &in_use, sizeof in_use);
    memcpy(slot + PRINT_POOL_DYNAMIC, &dynamic, sizeof dynamic);
    memcpy(slot + PRINT_POOL_LAST_DRAW, &last_draw, sizeof last_draw);
}

static uint32_t in_use_of(uint32_t index)
{
    uint32_t value;

    memcpy(&value, pool + index * PRINT_POOL_STRIDE + PRINT_POOL_IN_USE, sizeof value);
    return value;
}

static void test_the_rule(void)
{
    ut_section("which slots the engine has forgotten");
    ut_check(print_pool_slot_forgotten(1u, 0u, 12.5f),
             "in use, static and projected: the tick never visits it again");
    ut_check(!print_pool_slot_forgotten(0u, 0u, 12.5f), "a free slot is left alone");
    ut_check(!print_pool_slot_forgotten(1u, 1u, 12.5f),
             "a dynamic print is re-projected every pass and freed by the tick itself");
    ut_check(!print_pool_slot_forgotten(1u, 0u, 0.0f),
             "a static print not yet projected waits for its first pass");
    ut_check(print_pool_slot_forgotten(1u, 0u, not_a_number()),
             "a NaN projection time is not 0, the tick's own test, so it counts as projected");
}

static void test_the_sweep(void)
{
    uint8_t before[PRINT_POOL_STRIDE];

    ut_section("the sweep over a pool of four");
    set_slot(0u, 1u, 0u, 3.0f);
    set_slot(1u, 1u, 1u, 3.0f);
    set_slot(2u, 1u, 0u, 0.0f);
    set_slot(3u, 0u, 0u, 3.0f);
    memcpy(before, pool, sizeof before);
    ut_check(print_pool_sweep(pool, 4u, PRINT_POOL_STRIDE) == 1u, "it frees exactly one");
    ut_check(in_use_of(0u) == 0u, "the forgotten static print");
    ut_check(memcmp(before + 4u, pool + 4u, PRINT_POOL_STRIDE - 4u) == 0,
             "and touches nothing of that slot but its in use word");
    ut_check(in_use_of(1u) == 1u && in_use_of(2u) == 1u,
             "the dynamic print and the unprojected one stay in use");
    ut_check(print_pool_sweep(pool, 4u, PRINT_POOL_STRIDE) == 0u,
             "a second sweep finds nothing more");
    ut_check(print_pool_sweep(NULL, 4u, PRINT_POOL_STRIDE) == 0u, "no pool frees nothing");
    ut_check(print_pool_sweep(pool, 4u, PRINT_POOL_LAST_DRAW) == 0u,
             "a stride too short to hold the projection time is refused");
    ut_check(PRINT_POOL_SLOTS * PRINT_POOL_STRIDE == 0x4800u,
             "the engine's pool is 0x100 slots of 0x48 bytes");
}

/* decal_fix sweeps every frame and snow_mode sweeps after it while its footprints are on; the
 * second sweep of a frame must find nothing and change nothing. */
static void test_two_sweepers(void)
{
    uint8_t after_one[sizeof pool];

    ut_section("two DLLs sweeping the same pool");
    set_slot(0u, 1u, 0u, 3.0f);
    set_slot(1u, 1u, 0u, 7.5f);
    set_slot(2u, 1u, 1u, 3.0f);
    set_slot(3u, 1u, 0u, 0.0f);
    ut_check(print_pool_sweep(pool, 4u, PRINT_POOL_STRIDE) == 2u, "the first frees both forgotten");
    memcpy(after_one, pool, sizeof after_one);
    ut_check(print_pool_sweep(pool, 4u, PRINT_POOL_STRIDE) == 0u, "the second frees none");
    ut_check(memcmp(after_one, pool, sizeof pool) == 0, "and writes no byte of the pool");
}

int main(void)
{
    test_the_rule();
    test_the_sweep();
    test_two_sweepers();
    return ut_summary("print pool");
}
