/* print_pool_tally.c: when decal_fix says how many print slots a level needed freed.
 *
 * The sweep runs every frame and the log line is once per level, so the rule that matters is the
 * one that decides a level is over: a different world record, or the same record with a clock
 * that went back, which is a reload into the address the old level was freed from.
 */
#include "unittest.h"

#include "print_pool_tally.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define LEVEL_A 0x01230000u
#define LEVEL_B 0x04560000u

static float not_a_number(void)
{
    uint32_t bits = 0x7FC00000u;
    float    value;

    memcpy(&value, &bits, sizeof value);
    return value;
}

static void test_one_level(void)
{
    print_pool_tally_t tally;
    uint32_t           ended = 99u;

    memset(&tally, 0, sizeof tally);
    ut_section("one level, frame by frame");
    ut_check(!print_pool_tally_step(&tally, 0u, 0.0f, 0u, &ended) && ended == 0u,
             "the front end with no level says nothing");
    ut_check(!print_pool_tally_step(&tally, LEVEL_A, 0.0f, 0u, &ended),
             "the first level beginning ends nothing, there was none before it");
    ut_check(!print_pool_tally_step(&tally, LEVEL_A, 0.03f, 2u, &ended), "frees are added up");
    ut_check(!print_pool_tally_step(&tally, LEVEL_A, 0.06f, 3u, &ended), "frame after frame");
    ut_check(!print_pool_tally_step(&tally, LEVEL_A, 0.06f, 0u, &ended),
             "a paused frame, the clock standing still, ends nothing");
    ut_check(tally.freed == 5u, "five so far");
    ut_check(print_pool_tally_step(&tally, LEVEL_B, 0.0f, 1u, &ended) && ended == 5u,
             "a different world record ends the level with its five");
    ut_check(tally.freed == 1u, "and the new level counts from what its first frame freed");
}

static void test_reload_at_the_same_address(void)
{
    print_pool_tally_t tally;
    uint32_t           ended = 0u;

    memset(&tally, 0, sizeof tally);
    ut_section("a level reloaded into the same record");
    (void)print_pool_tally_step(&tally, LEVEL_A, 0.0f, 0u, &ended);
    (void)print_pool_tally_step(&tally, LEVEL_A, 312.5f, 7u, &ended);
    ut_check(print_pool_tally_step(&tally, LEVEL_A, 0.03f, 0u, &ended) && ended == 7u,
             "the clock going back from 312.5 to 0.03 ends it");
    ut_check(tally.freed == 0u && tally.clock == 0.03f, "and starts the next one at nothing");
    (void)print_pool_tally_step(&tally, LEVEL_A, 2.0f, 1u, &ended);
    ut_check(!print_pool_tally_step(&tally, LEVEL_A, 2.0f - 1.0f / 32.0f, 1u, &ended),
             "a clock a substep back, as MoverSubstepClock can leave it, is the same level");
    ut_check(!print_pool_tally_step(&tally, LEVEL_A, 2.0f - 1.0f / 32.0f - PRINT_POOL_TALLY_BACK,
                                    0u, &ended),
             "and so is one exactly the margin back from there");
    ut_check(tally.freed == 2u, "and its frees still count");
}

static void test_level_gone(void)
{
    print_pool_tally_t tally;
    uint32_t           ended = 0u;

    memset(&tally, 0, sizeof tally);
    ut_section("back to the front end");
    (void)print_pool_tally_step(&tally, LEVEL_A, 1.0f, 4u, &ended);
    ut_check(print_pool_tally_step(&tally, 0u, 0.0f, 3u, &ended) && ended == 4u,
             "the level pointer cleared ends the level");
    ut_check(tally.freed == 0u, "a frame with no level counts nothing");
    ut_check(!print_pool_tally_step(&tally, LEVEL_B, 0.0f, 0u, &ended) && ended == 0u,
             "and the next level beginning ends nothing, the gap before it was no level");
    ut_check(print_pool_tally_step(&tally, LEVEL_A, 0.5f, 0u, &ended) && ended == 0u,
             "a level that freed nothing still ends, with 0, for the caller to keep quiet about");
}

static void test_odd_input(void)
{
    print_pool_tally_t tally;
    uint32_t           ended = 0u;

    memset(&tally, 0, sizeof tally);
    ut_section("a clock that is not a number, and no tally");
    (void)print_pool_tally_step(&tally, LEVEL_A, 5.0f, 2u, &ended);
    ut_check(!print_pool_tally_step(&tally, LEVEL_A, not_a_number(), 1u, &ended),
             "a NaN clock does not end a level");
    ut_check(!print_pool_tally_step(&tally, LEVEL_A, 6.0f, 1u, &ended),
             "nor does the number after it");
    ut_check(tally.freed == 4u, "and nothing freed meanwhile was lost");
    ut_check(!print_pool_tally_step(NULL, LEVEL_A, 1.0f, 1u, &ended), "no tally, no answer");
    ut_check(!print_pool_tally_step(&tally, LEVEL_A, 7.0f, 1u, NULL), "no place for the answer");
}

int main(void)
{
    test_one_level();
    test_reload_at_the_same_address();
    test_level_gone();
    test_odd_input();
    return ut_summary("print pool tally");
}
