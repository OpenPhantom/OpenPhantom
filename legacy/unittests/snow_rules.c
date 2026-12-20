/* snow_rules.c: the footprints' ground gate and the settling ramp, against the real module.
 *
 * The ramp decides how much snow a level shows in its first minute and a half. The print pool
 * sweep the footprints rely on is common/print_pool.c, tested in print_pool.c.
 */
#include "unittest.h"

#include "snow_rules.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static float not_a_number(void)
{
    uint32_t bits = 0x7FC00000u;
    float    value;

    memcpy(&value, &bits, sizeof value);
    return value;
}

static void test_the_ground_gate(void)
{
    ut_section("footprints wait for the floor snow");
    ut_check(snow_print_ground_ready(0.7f, 1.0f), "the default cover, settled, prints");
    ut_check(snow_print_ground_ready(0.7f, 0.5f),
             "half settled at the default cover is exactly 0.35, and prints");
    ut_check(!snow_print_ground_ready(0.7f, 0.49f), "a little less settled does not");
    ut_check(snow_print_ground_ready(SNOW_PRINT_LEAST_GROUND, 1.0f),
             "a cover of exactly the least prints");
    ut_check(!snow_print_ground_ready(0.34f, 1.0f), "a cover just under it never does");
    ut_check(!snow_print_ground_ready(1.0f, 0.0f), "bare ground at a level's start does not");
    ut_check(!snow_print_ground_ready(not_a_number(), 1.0f), "a NaN cover does not");
    ut_check(!snow_print_ground_ready(1.0f, not_a_number()), "a NaN factor does not");
}

static void test_the_fade(void)
{
    ut_section("the flakes' fade");
    ut_near(snow_fade_toward(1.0f, 0.0f, 0.25f, 0.5f), 0.5, 1e-6,
            "a quarter second takes half of a half second fade");
    ut_near(snow_fade_toward(0.5f, 0.0f, 0.25f, 0.5f), 0.0, 0.0, "and the next quarter the rest");
    ut_near(snow_fade_toward(0.1f, 0.0f, 1.0f, 0.5f), 0.0, 0.0, "a long step stops at the target");
    ut_near(snow_fade_toward(0.0f, 1.0f, 0.1f, 0.5f), 0.2, 1e-6, "back in at the same rate");
    ut_near(snow_fade_toward(0.4f, 0.4f, 1.0f, 0.5f), 0.4, 1e-6, "at the target it stays");
    ut_near(snow_fade_toward(0.5f, 0.0f, -1.0f, 0.5f), 0.5, 0.0, "a negative step moves nothing");
    ut_near(snow_fade_toward(not_a_number(), 1.0f, 0.1f, 0.5f), 1.0, 0.0,
            "a fade that is not a number starts at its target");
    ut_near(snow_fade_toward(1.0f, 0.0f, 0.1f, 0.0f), 0.0, 0.0, "an empty span jumps");
    ut_near(snow_fade_toward(0.0f, 2.0f, 10.0f, 0.5f), 1.0, 0.0, "a target over 1 is held to 1");
}

static void test_the_ramp(void)
{
    ut_section("the settling ramp");
    ut_near(snow_ramp(0.0f, 90.0f), 0.0, 0.0, "at the level's start the floors are bare");
    ut_near(snow_ramp(45.0f, 90.0f), 0.5, 1e-6, "half way, half white");
    ut_near(snow_ramp(90.0f, 90.0f), 1.0, 0.0, "at the end, fully white");
    ut_near(snow_ramp(91.0f, 90.0f), 1.0, 0.0, "and past it, still fully white");
    ut_near(snow_ramp(-1.0f, 90.0f), 0.0, 0.0, "a time before the start is bare");
    ut_near(snow_ramp(not_a_number(), 90.0f), 1.0, 0.0, "a NaN time shows the snow settled");
    ut_near(snow_ramp(10.0f, 0.0f), 1.0, 0.0, "an empty span shows the snow settled");

    ut_check(snow_ramp_count(700u, 0.0f) == 0u, "no flakes at a factor of 0");
    ut_check(snow_ramp_count(700u, 1.0f) == 700u, "all of them at 1");
    ut_check(snow_ramp_count(700u, 0.5f) == 350u, "half of them at 0.5");
    ut_check(snow_ramp_count(700u, 0.0001f) == 1u, "the first flake shows at once");
    ut_check(snow_ramp_count(700u, 1.5f) == 700u, "a factor over 1 draws them all, no more");
    ut_check(snow_ramp_count(700u, -1.0f) == 0u, "a negative factor draws none");
    ut_check(snow_ramp_count(700u, not_a_number()) == 700u, "a NaN factor draws them all");
    ut_check(snow_ramp_count(0u, 0.5f) == 0u, "an empty field draws nothing");
}

int main(void)
{
    test_the_ground_gate();
    test_the_fade();
    test_the_ramp();
    return ut_summary("snow rules");
}
