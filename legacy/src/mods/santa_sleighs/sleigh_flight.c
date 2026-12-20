/* sleigh_flight.c: see sleigh_flight.h. */
#include "sleigh_flight.h"

#include <math.h>
#include <string.h>

#define RADIANS        0.017453293f

/* Units a second, each second. */
#define GAIN           7.0f
#define EASE_OFF       5.0f
#define BRAKE          12.0f

/* Below this it hangs in the air. */
#define HANGS_BELOW    0.3f

/* From here on the nose points it. Slower, the stick also moves it straight up and down. */
#define FLIES_FROM     3.0f
#define HANG_RISE      2.5f

/* Seconds in which most of a change is made. */
#define TURN_TIME      0.16f
#define NOSE_TIME      0.28f
#define LEAN_TIME      0.20f
#define RISE_TIME      0.18f

#define LIFT_OFF       3.0f        /* a second, for each unit it is short of FLIGHT_OFF_FLOOR */
#define COME_DOWN_LEAST 1.2f
#define COME_DOWN_MOST 5.0f
#define SINK           4.0f        /* units a second, when the floor drops away under the ceiling */
#define DOWN_AT        0.04f

static float limit(float value, float most)
{
    return (value > most) ? most : (value < -most) ? -most : (value == value) ? value : 0.0f;
}

static void ease(float *value, float to, float time, float seconds)
{
    *value += (to - *value) * (1.0f - expf(-seconds / time));
}

static void go_to_speed(float *speed, float to, float slowing, float seconds)
{
    float step = ((to > *speed) ? GAIN : slowing) * seconds;

    *speed += limit(to - *speed, step);
}

static flight_move_t move_of(const flight_t *flight, float seconds)
{
    flight_move_t move;

    move.turn  = flight->turning * seconds;
    move.ahead = flight->speed * cosf(flight->nose * RADIANS) * seconds;
    move.up    = (flight->speed * sinf(flight->nose * RADIANS) + flight->rise) * seconds;
    return move;
}

static void lean_into_turn(flight_t *flight, float flies, float seconds)
{
    float part = -flight->turning / FLIGHT_TURN_MOST * (0.3f + 0.7f * flies);

    ease(&flight->lean, part * FLIGHT_LEAN_MOST, LEAN_TIME, seconds);
}

flight_move_t flight_step(flight_t *flight, const flight_wish_t *wish, float going_speed,
                          float over, float seconds)
{
    float turn = limit(wish->turn, 1.0f);
    float climb = limit(wish->climb, 1.0f);
    float speed = 0.0f;
    float flies;
    float rise;

    if (wish->faster) {
        flight->going = true;
    } else if (wish->slower && flight->speed <= HANGS_BELOW) {
        flight->going = false;
    }
    if (flight->going && !(wish->slower && !wish->faster)) {
        speed = going_speed * (wish->faster ? FLIGHT_FASTER : 1.0f);
    }
    go_to_speed(&flight->speed, speed, wish->slower ? BRAKE : EASE_OFF, seconds);

    flies = fminf(flight->speed / FLIES_FROM, 1.0f);
    ease(&flight->turning, turn * FLIGHT_TURN_MOST, TURN_TIME, seconds);
    ease(&flight->nose, climb * FLIGHT_NOSE_MOST * flies, NOSE_TIME, seconds);
    lean_into_turn(flight, flies, seconds);

    rise = climb * HANG_RISE * (1.0f - flies);
    if (flight->going && over < FLIGHT_OFF_FLOOR) {
        rise += (FLIGHT_OFF_FLOOR - fmaxf(over, 0.0f)) * LIFT_OFF;
    }
    ease(&flight->rise, rise, RISE_TIME, seconds);
    return move_of(flight, seconds);
}

flight_move_t flight_land(flight_t *flight, float over, float seconds)
{
    float down = fminf(fmaxf(over, 0.0f) * 1.5f + COME_DOWN_LEAST, COME_DOWN_MOST);

    flight->going = false;
    go_to_speed(&flight->speed, 0.0f, BRAKE, seconds);
    ease(&flight->turning, 0.0f, TURN_TIME, seconds);
    ease(&flight->nose, 0.0f, NOSE_TIME * 0.5f, seconds);
    lean_into_turn(flight, 1.0f, seconds);
    ease(&flight->rise, -down, RISE_TIME, seconds);
    return move_of(flight, seconds);
}

bool flight_landed(const flight_t *flight, float over)
{
    return over <= DOWN_AT && flight->speed <= HANGS_BELOW;
}

void flight_hold(const float from[3], const float last[3], bool over_floor, float floor,
                 float seconds, float to[3])
{
    float highest = (over_floor ? floor : last[2]) + FLIGHT_CEILING;
    float x = to[0] - last[0];
    float y = to[1] - last[1];
    float out = hypotf(x, y);

    /* Where the floor drops away it sinks to the new height a little at a time. */
    if (to[2] > highest) {
        to[2] = fmaxf(highest, fminf(to[2], from[2] - SINK * seconds));
    }
    if (over_floor) {
        to[2] = fmaxf(to[2], floor);
        return;
    }
    to[2] = fmaxf(to[2], last[2]);
    if (out > FLIGHT_OUT_MOST) {
        to[0] = last[0] + x * FLIGHT_OUT_MOST / out;
        to[1] = last[1] + y * FLIGHT_OUT_MOST / out;
    }
}

void flight_pose(float nose, float lean, float matrix[12])
{
    float sn = sinf(nose * RADIANS);
    float cn = cosf(nose * RADIANS);
    float sl = sinf(lean * RADIANS);
    float cl = cosf(lean * RADIANS);

    /* The engine's own order, bapmap_eulerToMatrix with no heading. */
    memset(matrix, 0, 12u * sizeof matrix[0]);
    matrix[0] = cl;
    matrix[1] = sl * sn;
    matrix[2] = -sl * cn;
    matrix[4] = cn;
    matrix[5] = sn;
    matrix[6] = sl;
    matrix[7] = -sn * cl;
    matrix[8] = cl * cn;
}
