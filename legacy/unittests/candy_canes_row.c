/* candy_canes_row.c: the candy canes' rows of the Festive group, against the real module.
 *
 * What would be silent if it were wrong: a number written outside the range candy_canes.dll clamps
 * to, so the file and the cane disagree, and a reset that leaves a key behind or turns the canes
 * off. The writes go to this test program's own settings file, beside it.
 */
#include "unittest.h"

#include "candy_canes_row.h"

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

static bool near(float value, float wanted)
{
    return value > wanted - 0.0001f && value < wanted + 0.0001f;
}

static void test_keys(void)
{
    float value = 0.0f;

    ut_section("each key written clamped and read back as candy_canes.dll reads it");
    ut_check(candy_canes_stripes_set(3.0f) && candy_canes_stripes_get(&value) && value == 4.0f,
             "one stripe under the least is written as 4");
    ut_check(candy_canes_stripes_set(15.0f) && candy_canes_stripes_get(&value) && value == 14.0f,
             "and one over the most as 14");
    ut_check(candy_canes_stripes_set(9.6f) && candy_canes_stripes_get(&value) && value == 10.0f,
             "a count between two is written as the nearest whole one");
    ut_check(candy_canes_stripes_set(not_a_number()) && candy_canes_stripes_get(&value) &&
                 value == CANES_STRIPES_STANDARD, "a NaN count is written as the standard 8");
    ut_check(candy_canes_thickness_set(0.45f) && candy_canes_thickness_get(&value) &&
                 near(value, 0.5f), "a thickness one step under the least is written as 0.5");
    ut_check(candy_canes_thickness_set(2.05f) && candy_canes_thickness_get(&value) &&
                 near(value, 2.0f), "and one step over the most as 2");
    ut_check(candy_canes_thickness_set(not_a_number()) && candy_canes_thickness_get(&value) &&
                 near(value, CANES_THICKNESS_STANDARD),
             "a NaN thickness is written as the standard 1");
    ut_check(candy_canes_straight_set(true) && candy_canes_straight_get() &&
                 candy_canes_own_set(true) && candy_canes_own_get(),
             "both switches of the look are read as they were written");
}

static void test_reset(void)
{
    float stripes = 0.0f;
    float thickness = 0.0f;

    ut_section("the reset");
    ut_check(candy_canes_row_set(true) && candy_canes_straight_set(true) &&
                 candy_canes_own_set(true) && candy_canes_stripes_set(12.0f) &&
                 candy_canes_thickness_set(1.75f) && candy_canes_reset(), "every write lands");
    ut_check(candy_canes_stripes_get(&stripes) && candy_canes_thickness_get(&thickness) &&
                 stripes == 8.0f && near(thickness, 1.0f) && !candy_canes_straight_get() &&
                 !candy_canes_own_get(), "and all four of the look are back");
    ut_check(candy_canes_row_get(), "while the canes themselves stay on");
    ut_check(candy_canes_row_set(false) && !candy_canes_row_get(), "until their switch is off");
    ut_check(!candy_canes_row_available(), "unoffered in a process without candy_canes.dll");
}

int main(void)
{
    test_keys();
    test_reset();
    return ut_summary("the candy canes' rows");
}
