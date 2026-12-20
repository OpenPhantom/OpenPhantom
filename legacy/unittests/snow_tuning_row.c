/* snow_tuning_row.c: the four snow numbers of the Festive group, against the real module.
 *
 * What would be silent if it were wrong: a typed "1.5x" taken as 1.5 on a row with no unit, a
 * number written outside the range snow_mode.dll clamps to, so the file and the snow disagree,
 * and a NaN written as an end of a track instead of as the default. The writes go to this test
 * program's own settings file, beside it.
 */
#include "unittest.h"

#include "snow_tuning_row.h"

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

static float infinity(void)
{
    uint32_t bits = 0x7F800000u;
    float    value;

    memcpy(&value, &bits, sizeof value);
    return value;
}

static void test_clamp(void)
{
    ut_section("the clamp");
    ut_near(snow_tuning_clamp(1.5f, 0.5f, 3.0f, 1.0f), 1.5, 0.0, "a value inside is kept");
    ut_near(snow_tuning_clamp(0.5f, 0.5f, 3.0f, 1.0f), 0.5, 0.0, "the least is kept");
    ut_near(snow_tuning_clamp(3.0f, 0.5f, 3.0f, 1.0f), 3.0, 0.0, "the most is kept");
    ut_near(snow_tuning_clamp(0.49f, 0.5f, 3.0f, 1.0f), 0.5, 0.0, "just under the least is held");
    ut_near(snow_tuning_clamp(3.01f, 0.5f, 3.0f, 1.0f), 3.0, 0.0, "just over the most is held");
    ut_near(snow_tuning_clamp(not_a_number(), 0.5f, 3.0f, 1.0f), 1.0, 0.0,
            "NaN becomes the standard, never an end");
    ut_near(snow_tuning_clamp(infinity(), 0.5f, 3.0f, 1.0f), 1.0, 0.0,
            "infinity becomes the standard as well");
}

static void test_parse(void)
{
    float value = -1.0f;

    ut_section("what a typed number may be");
    ut_check(snow_tuning_parse("700", &value) && value == 700.0f, "a whole number is read");
    ut_check(snow_tuning_parse("1.25", &value) && value > 1.2499f && value < 1.2501f,
             "a decimal point is read on any locale");
    ut_check(snow_tuning_parse("0", &value) && value == 0.0f, "zero is read");
    value = -1.0f;
    ut_check(!snow_tuning_parse("1.5x", &value) && value == -1.0f,
             "a trailing x is refused and nothing is written");
    ut_check(!snow_tuning_parse("1.", &value), "a number ending in its point is refused");
    ut_check(!snow_tuning_parse("-1", &value), "a sign is refused");
    ut_check(!snow_tuning_parse("1.2.3", &value), "a second point is refused");
    ut_check(!snow_tuning_parse("abc", &value), "letters are refused");
    ut_check(!snow_tuning_parse("", &value), "empty text is refused");
    ut_check(!snow_tuning_parse(NULL, &value), "no text is refused");
    ut_check(!snow_tuning_parse("1", NULL), "nowhere to write is refused");
}

static void test_format(void)
{
    char text[16];

    ut_section("the chips");
    snow_tuning_format_count(700.0f, text, sizeof text);
    ut_check(strcmp(text, "700") == 0, "the count is a whole number");
    snow_tuning_format_count(699.6f, text, sizeof text);
    ut_check(strcmp(text, "700") == 0, "and rounded to the nearest");
    snow_tuning_format_scale(1.0f, text, sizeof text);
    ut_check(strcmp(text, "1.00") == 0, "a scale has two decimals and no unit");
    snow_tuning_format_scale(0.25f, text, sizeof text);
    ut_check(strcmp(text, "0.25") == 0, "the fall speed's least reads as typed");
    memcpy(text, "unchanged", 10);
    snow_tuning_format_scale(1.0f, text, 0u);
    ut_check(strcmp(text, "unchanged") == 0, "a buffer of no size is left alone");
    snow_tuning_format_count(2000.0f, text, 3u);
    ut_check(strlen(text) == 2u, "a short buffer is cut and terminated");
}

static void test_keys(void)
{
    float value = 0.0f;

    ut_section("each key written clamped and read back as snow_mode.dll reads it");
    ut_check(snow_flakes_row_set(2500.0f) && snow_flakes_row_get(&value) && value == 2000.0f,
             "one flake count past the most is written as the most");
    ut_check(snow_flakes_row_set(-5.0f) && snow_flakes_row_get(&value) && value == 0.0f,
             "a negative count is written as none");
    ut_check(snow_flakes_row_set(704.6f) && snow_flakes_row_get(&value) && value == 705.0f,
             "a count between steps is written as the nearest whole number");
    ut_check(snow_flakes_row_set(not_a_number()) && snow_flakes_row_get(&value) &&
                 value == SNOW_FLAKES_STANDARD,
             "a NaN count is written as the standard 700");

    ut_check(snow_flake_size_row_set(0.1f) && snow_flake_size_row_get(&value) && value == 0.5f,
             "a flake size under the least is written as 0.5");
    ut_check(snow_flake_size_row_set(9.0f) && snow_flake_size_row_get(&value) && value == 3.0f,
             "and over the most as 3");
    ut_check(snow_fall_speed_row_set(not_a_number()) && snow_fall_speed_row_get(&value) &&
                 value == SNOW_FALL_SPEED_STANDARD,
             "a NaN fall speed is written as the standard 1");
    ut_check(snow_fall_speed_row_set(0.24f) && snow_fall_speed_row_get(&value) && value == 0.25f,
             "one hundredth under the least fall speed is written as 0.25");
    ut_check(snow_fall_speed_row_set(2.35f) && snow_fall_speed_row_get(&value) &&
                 value > 2.3499f && value < 2.3501f,
             "a fall speed inside the range comes back as written");
    ut_check(snow_floor_cover_row_set(1.5f) && snow_floor_cover_row_get(&value) && value == 1.0f,
             "a floor cover over 1 is written as 1");
    ut_check(snow_floor_cover_row_set(0.7f) && snow_floor_cover_row_get(&value) &&
                 value > 0.6999f && value < 0.7001f,
             "and the standard 0.7 comes back as 0.7");
}

static void test_reset(void)
{
    float flakes = 0.0f;
    float size = 0.0f;
    float speed = 0.0f;
    float cover = 0.0f;

    ut_section("the reset");
    ut_check(snow_flakes_row_set(1500.0f) && snow_flake_size_row_set(2.5f) &&
                 snow_fall_speed_row_set(0.5f) && snow_floor_cover_row_set(0.2f),
             "four numbers set away from their standards");
    ut_check(snow_tuning_reset(), "the reset writes all four");
    ut_check(snow_flakes_row_get(&flakes) && snow_flake_size_row_get(&size) &&
                 snow_fall_speed_row_get(&speed) && snow_floor_cover_row_get(&cover) &&
                 flakes == SNOW_FLAKES_STANDARD && size == SNOW_FLAKE_SIZE_STANDARD &&
                 speed == SNOW_FALL_SPEED_STANDARD && cover > 0.6999f && cover < 0.7001f,
             "and they read back as 700, 1, 1 and 0.7");
}

int main(void)
{
    test_clamp();
    test_parse();
    test_format();
    test_keys();
    test_reset();
    return ut_summary("snow tuning rows");
}
