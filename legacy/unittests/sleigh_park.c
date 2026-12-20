/* sleigh_park.c: where the parked sleigh goes, against the real sleigh_park.c.
 *
 * What would be silent if it were wrong: a sleigh parked past a ledge or on the floor below, one
 * the player can enter through a ceiling, and a slide that turns the long way round.
 */
#include "unittest.h"

#include "sleigh_park.h"

#include <math.h>
#include <stdbool.h>

#define PI 3.14159265f

static const sleigh_place_t PLAYER = { { 10.0f, 20.0f, 5.0f }, 0.0f };

static bool flat(const float at[3], float *height)
{
    (void)at;
    *height = 5.1f;
    return true;
}

/* Nothing ahead of the player. */
static bool ledge_ahead(const float at[3], float *height)
{
    *height = 5.0f;
    return at[1] < 20.5f;
}

/* A gap a step wide, with floor again past it. */
static bool gap_around(const float at[3], float *height)
{
    float x = at[0] - 10.0f;
    float y = at[1] - 20.0f;

    *height = 5.0f;
    return x * x + y * y > 2.0f * 2.0f;
}

static bool storey_below(const float at[3], float *height)
{
    (void)at;
    *height = 2.0f;
    return true;
}

static bool no_floor(const float at[3], float *height)
{
    (void)at;
    (void)height;
    return false;
}

static float away(const sleigh_place_t *place)
{
    return hypotf(place->at[0] - PLAYER.at[0], place->at[1] - PLAYER.at[1]);
}

static void test_spots(void)
{
    sleigh_place_t turned = PLAYER;
    sleigh_place_t spot = sleigh_park_spot(&PLAYER, flat);

    ut_section("the spot");
    ut_check(spot.at[1] > 22.0f && fabsf(spot.at[0] - 10.0f) < 0.001f,
             "ahead of the player on an open floor");
    ut_near(spot.at[2], 5.1f, 0.0001f, "on the floor there and not at the player's height");
    ut_check(sleigh_park_in_reach(&spot, PLAYER.at), "and near enough to get in at once");
    turned.turn = PI * 0.5f;
    spot = sleigh_park_spot(&turned, flat);
    ut_check(spot.at[0] < 8.0f && fabsf(spot.at[1] - 20.0f) < 0.001f,
             "ahead follows the way the player points");
    spot = sleigh_park_spot(&PLAYER, ledge_ahead);
    ut_check(spot.at[1] < 20.5f && away(&spot) > 2.0f, "not past a ledge, to the side instead");
    spot = sleigh_park_spot(&PLAYER, gap_around);
    ut_near(away(&spot), 0.0f, 0.0001f, "never across a gap: where the player stands");
    spot = sleigh_park_spot(&PLAYER, storey_below);
    ut_near(away(&spot), 0.0f, 0.0001f, "nor on the floor below");
    spot = sleigh_park_spot(&PLAYER, no_floor);
    ut_near(spot.at[2], 5.0f, 0.0001f, "with no answer it keeps the player's height");
}

static void test_reach(void)
{
    const float beside[3] = { 11.5f, 21.5f, 5.3f };
    const float far_off[3] = { 13.0f, 20.0f, 5.0f };
    const float above[3] = { 10.0f, 20.0f, 7.0f };

    ut_section("who can get in");
    ut_check(sleigh_park_in_reach(&PLAYER, beside), "a player beside it");
    ut_check(!sleigh_park_in_reach(&PLAYER, far_off), "not one three units off");
    ut_check(!sleigh_park_in_reach(&PLAYER, above), "nor one on the floor above");
}

static void test_slide(void)
{
    const sleigh_place_t from = { { 0.0f, 0.0f, 0.0f }, 3.0f };
    const sleigh_place_t to = { { 2.0f, 4.0f, 1.0f }, -3.0f };
    sleigh_place_t       at = sleigh_park_between(&from, &to, 0.5f);

    ut_section("the slide to the player's feet");
    ut_check(fabsf(at.at[0] - 1.0f) < 0.001f && fabsf(at.at[1] - 2.0f) < 0.001f &&
                 fabsf(at.at[2] - 0.5f) < 0.001f,
             "half way there at half time");
    ut_near(at.turn, PI, 0.001f, "turning the short way round");
    at = sleigh_park_between(&from, &to, 9.0f);
    ut_near(at.at[1], 4.0f, 0.001f, "and no further than the end");
    at = sleigh_park_between(&from, &to, -1.0f);
    ut_near(at.at[1], 0.0f, 0.001f, "nor before the start");
}

static void test_matrix(void)
{
    const sleigh_place_t place = { { 1.0f, 2.0f, 3.0f }, 0.7f };
    sleigh_place_t       back;
    float                m[12];

    ut_section("a place and its matrix");
    sleigh_park_matrix(&place, m);
    back = sleigh_park_of(m);
    ut_check(fabsf(back.turn - 0.7f) < 0.0001f && back.at[0] == 1.0f && back.at[2] == 3.0f,
             "there and back");
    ut_check(m[3] < 0.0f && m[4] > 0.0f && m[8] == 1.0f,
             "a turn goes anticlockwise and the sleigh stands upright");
}

int main(void)
{
    test_spots();
    test_reach();
    test_slide();
    test_matrix();
    return ut_summary("the parked sleigh");
}
