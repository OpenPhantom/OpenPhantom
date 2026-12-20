/* hats_tuning_row.c: the four Santa hat numbers of the Festive group, against the real module.
 *
 * What would be silent if it were wrong: a number written outside the range santa_hats.dll clamps
 * to, so the file and the hats disagree, a NaN written as an end of a track instead of as the
 * standard, and a reset that leaves one of the four behind. The writes go to this test program's
 * own settings file, beside it.
 */
#include "unittest.h"

#include "hats_tuning_row.h"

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

    ut_section("each key written clamped and read back as santa_hats.dll reads it");
    ut_check(hats_size_row_set(0.45f) && hats_size_row_get(&value) && near(value, 0.5f),
             "a size one step under the least is written as 0.5");
    ut_check(hats_size_row_set(2.05f) && hats_size_row_get(&value) && near(value, 2.0f),
             "and one step over the most as 2");
    ut_check(hats_fold_row_set(-1.0f) && hats_fold_row_get(&value) && value == 0.0f,
             "a fold one degree under the least is written as 0");
    ut_check(hats_fold_row_set(181.0f) && hats_fold_row_get(&value) && value == 180.0f,
             "and one over the most as 180");
    ut_check(hats_fold_row_set(97.6f) && hats_fold_row_get(&value) && value == 98.0f,
             "a fold between steps is written as the nearest whole degree");
    ut_check(hats_flop_row_set(1.01f) && hats_flop_row_get(&value) && near(value, 1.0f),
             "a flop one step over the most is written as 1");
    ut_check(hats_flop_row_set(-0.01f) && hats_flop_row_get(&value) && near(value, 0.0f),
             "and one under the least as 0");
    ut_check(hats_bobble_row_set(0.09f) && hats_bobble_row_get(&value) && near(value, 0.1f),
             "a bobble one step under the least is written as 0.1");
    ut_check(hats_bobble_row_set(0.61f) && hats_bobble_row_get(&value) && near(value, 0.6f),
             "and one over the most as 0.6");
    ut_check(hats_size_row_set(not_a_number()) && hats_size_row_get(&value) &&
                 near(value, HATS_SIZE_STANDARD),
             "a NaN size is written as the standard 1");
    ut_check(hats_fold_row_set(not_a_number()) && hats_fold_row_get(&value) &&
                 value == HATS_FOLD_STANDARD,
             "a NaN fold is written as the standard 140");
}

static void test_reset(void)
{
    float size = 0.0f;
    float fold = 0.0f;
    float flop = 0.0f;
    float bobble = 0.0f;

    ut_section("the reset");
    (void)hats_size_row_set(1.75f);
    (void)hats_fold_row_set(30.0f);
    (void)hats_flop_row_set(0.9f);
    (void)hats_bobble_row_set(0.5f);
    ut_check(hats_tuning_reset(), "the reset writes all four");
    ut_check(hats_size_row_get(&size) && hats_fold_row_get(&fold) && hats_flop_row_get(&flop) &&
                 hats_bobble_row_get(&bobble) && near(size, 1.0f) && fold == 140.0f &&
                 near(flop, 0.5f) && near(bobble, 0.28f),
             "and each reads back as the standard the hats were first played with");
}

int main(void)
{
    test_keys();
    test_reset();
    return ut_summary("hats tuning rows");
}
