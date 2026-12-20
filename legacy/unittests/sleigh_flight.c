/* sleigh_flight.c: how the sleigh flies, against the real sleigh_flight.c.
 *
 * What would be silent if it were wrong: a sleigh that sets off by itself, sinks through a floor,
 * leaves the level, leans out of its turn, or never comes to rest to let the player out.
 */
#include "unittest.h"

#include "sleigh_flight.h"

#include <math.h>
#include <stdbool.h>

#define STEP  (1.0f / 32.0f)
#define GOING 7.0f
#define HIGH  5.0f

static const flight_wish_t NOTHING = { 0.0f, 0.0f, false, false };
static const flight_wish_t GO      = { 0.0f, 0.0f, true, false };
static const flight_wish_t STOP    = { 0.0f, 0.0f, false, true };

static bool near_to(float a, float b, float by)
{
    return fabsf(a - b) <= by;
}

/* `seconds` of the same wish, and the last step of it. */
static flight_move_t fly(flight_t *flight, flight_wish_t wish, float seconds, float over)
{
    flight_move_t move = { 0.0f, 0.0f, 0.0f };
    int           i;

    for (i = 0; i < (int)(seconds / STEP); ++i) {
        move = flight_step(flight, &wish, GOING, over, STEP);
    }
    return move;
}

static void test_speed(void)
{
    flight_t      flight = { 0 };
    flight_move_t move;

    ut_section("going and stopping");
    move = fly(&flight, NOTHING, 2.0f, 0.0f);
    ut_check(move.ahead == 0.0f && move.up == 0.0f && move.turn == 0.0f,
             "with nothing asked it stays where it is");
    move = flight_step(&flight, &GO, GOING, 0.0f, STEP);
    ut_check(move.ahead > 0.0f, "a press sets off");
    (void)fly(&flight, NOTHING, 4.0f, HIGH);
    ut_check(near_to(flight.speed, GOING, 0.01f), "let go, it goes on at its own speed");
    (void)fly(&flight, GO, 4.0f, HIGH);
    ut_check(near_to(flight.speed, GOING * FLIGHT_FASTER, 0.01f), "held, it is faster");
    (void)fly(&flight, STOP, 0.1f, HIGH);
    (void)fly(&flight, NOTHING, 4.0f, HIGH);
    ut_check(near_to(flight.speed, GOING, 0.01f), "a short brake only slows it down");
    (void)fly(&flight, STOP, 4.0f, HIGH);
    ut_check(flight.speed == 0.0f, "a long one stops it");
    move = fly(&flight, NOTHING, 2.0f, HIGH);
    ut_check(move.ahead == 0.0f && near_to(move.up, 0.0f, 1.0e-4f), "and then it hangs there");
}

static void test_steering(void)
{
    flight_t      flight = { 0 };
    flight_wish_t wish = { 1.0f, 0.0f, true, false };
    flight_move_t move;

    ut_section("steering");
    move = fly(&flight, wish, 3.0f, HIGH);
    ut_check(near_to(move.turn, FLIGHT_TURN_MOST * STEP, 0.01f) && flight.lean < -30.0f,
             "to the left it turns by a growing heading and leans left");
    wish.turn = -1.0f;
    move = fly(&flight, wish, 3.0f, HIGH);
    ut_check(move.turn < 0.0f && flight.lean > 30.0f, "to the right both the other way");
    wish.turn = 0.0f;
    (void)fly(&flight, wish, 3.0f, HIGH);
    ut_check(near_to(flight.lean, 0.0f, 0.1f), "let go, it is upright again");

    wish.climb = 1.0f;
    move = fly(&flight, wish, 3.0f, HIGH);
    ut_check(near_to(flight.nose, FLIGHT_NOSE_MOST, 0.1f) && move.up > 0.0f &&
                 near_to(move.up, move.ahead, 0.01f),
             "with its nose up it climbs the way it points");
    wish.climb = -1.0f;
    move = fly(&flight, wish, 3.0f, HIGH);
    ut_check(move.up < 0.0f && move.ahead > 0.0f, "and with it down it dives");

    flight = (flight_t){ 0 };
    wish.faster = false;
    wish.climb = 1.0f;
    move = fly(&flight, wish, 1.0f, HIGH);
    ut_check(move.up > 0.0f && move.ahead == 0.0f && near_to(flight.nose, 0.0f, 0.01f),
             "hanging it goes straight up, and stays level");
    wish.turn = NAN;
    wish.climb = NAN;
    move = fly(&flight, wish, 1.0f, HIGH);
    ut_check(isfinite(move.turn) && isfinite(move.up) && isfinite(move.ahead),
             "a stick that is no number is at rest");
}

static void test_floor(void)
{
    flight_t      flight = { 0 };
    flight_move_t move;
    float         over = 0.0f;
    int           i;

    ut_section("the floor");
    for (i = 0; i < 128; ++i) {
        move = flight_step(&flight, &GO, GOING, over, STEP);
        over += move.up;
    }
    ut_checkf(over > 0.6f && over < 1.2f, "setting off it lifts off, to %.2f", (double)over);

    over = 9.0f;
    for (i = 0; i < 32 * 10 && !flight_landed(&flight, over); ++i) {
        over = fmaxf(over + flight_land(&flight, over, STEP).up, 0.0f);
    }
    ut_checkf(flight_landed(&flight, over) && i > 32 && i < 32 * 6,
              "from nine units up it is down after %.1f seconds", (double)((float)i * STEP));
    ut_check(near_to(flight.nose, 0.0f, 0.5f) && near_to(flight.lean, 0.0f, 0.5f), "and level");
}

static void test_hold(void)
{
    const float from[3] = { 0.0f, 0.0f, 10.0f };
    const float last[3] = { 0.0f, 0.0f, 4.0f };
    float       to[3] = { 1.0f, 0.0f, 3.0f };

    ut_section("what the floor allows");
    flight_hold(from, last, true, 4.0f, STEP, to);
    ut_check(to[2] == 4.0f && to[0] == 1.0f, "never under the floor");
    to[2] = 10.2f;
    flight_hold(from, last, true, 4.0f, STEP, to);
    ut_check(to[2] == 10.2f, "free between the floor and the ceiling");
    to[2] = 10.2f;
    flight_hold(from, last, true, -20.0f, STEP, to);
    ut_check(to[2] < 10.0f && to[2] > 9.5f, "the floor drops away and it sinks a little a step");
    to[0] = 30.0f;
    to[2] = 10.0f;
    flight_hold(from, last, false, 0.0f, STEP, to);
    ut_check(near_to(to[0], FLIGHT_OUT_MOST, 0.001f), "over no floor it stays near the last one");
    to[0] = 2.0f;
    to[2] = 1.0f;
    flight_hold(from, last, false, 0.0f, STEP, to);
    ut_check(to[0] == 2.0f && to[2] == 4.0f, "and no lower than that one");
}

static void test_pose(void)
{
    float m[12];

    ut_section("the pose");
    flight_pose(0.0f, 0.0f, m);
    ut_check(m[0] == 1.0f && m[4] == 1.0f && m[8] == 1.0f && m[5] == 0.0f && m[2] == 0.0f,
             "level it changes nothing");
    flight_pose(30.0f, 0.0f, m);
    ut_check(near_to(m[5], 0.5f, 0.001f) && near_to(m[7], -0.5f, 0.001f),
             "with the nose up the way ahead points up");
    flight_pose(0.0f, 30.0f, m);
    ut_check(near_to(m[2], -0.5f, 0.001f) && near_to(m[6], 0.5f, 0.001f),
             "leaning right the right side is down");
    flight_pose(30.0f, -40.0f, m);
    ut_check(near_to(m[0] * m[3] + m[1] * m[4] + m[2] * m[5], 0.0f, 1.0e-5f) &&
                 near_to(m[0] * m[6] + m[1] * m[7] + m[2] * m[8], 0.0f, 1.0e-5f) &&
                 near_to(m[6] * m[6] + m[7] * m[7] + m[8] * m[8], 1.0f, 1.0e-5f),
             "and it is a turn and no more");
}

int main(void)
{
    test_speed();
    test_steering();
    test_floor();
    test_hold();
    test_pose();
    return ut_summary("the sleigh in flight");
}
