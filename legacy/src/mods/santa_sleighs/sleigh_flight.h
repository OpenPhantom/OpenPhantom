/* sleigh_flight.h: how the sleigh flies, with no engine in it.
 *
 * It flies the way its nose points, as a starfighter does. The stick turns it and lifts or drops
 * the nose, it leans into its turns, and it levels out when the stick is let go. Angles are in
 * degrees. A turn is + to the left, the nose + up and a lean + to the right.
 */
#ifndef SANTA_SLEIGHS_SLEIGH_FLIGHT_H
#define SANTA_SLEIGHS_SLEIGH_FLIGHT_H

#include <stdbool.h>

#define FLIGHT_TURN_MOST  95.0f    /* a second */
#define FLIGHT_NOSE_MOST  45.0f
#define FLIGHT_LEAN_MOST  42.0f
#define FLIGHT_FASTER     1.7f     /* times the going speed */

/* Going, it keeps this far off the floor. */
#define FLIGHT_OFF_FLOOR  0.9f

/* No higher than this over the floor below it. */
#define FLIGHT_CEILING    14.0f

/* No further than this from the last floor it was over, so it cannot leave the level. */
#define FLIGHT_OUT_MOST   10.0f

/* What the player asks for. */
typedef struct flight_wish {
    float turn;             /* -1 to 1, + to the left */
    float climb;            /* -1 to 1, + up */
    bool  faster;           /* the first press sets off */
    bool  slower;           /* held, it stops and then hangs in the air */
} flight_wish_t;

typedef struct flight {
    float speed;            /* units a second, along the nose */
    float turning;          /* degrees a second */
    float nose;
    float lean;
    float rise;             /* units a second besides, hanging or lifting off */
    bool  going;
} flight_t;

/* One step of the way. */
typedef struct flight_move {
    float turn;             /* degrees */
    float ahead;            /* units along the floor */
    float up;
} flight_move_t;

/* A step of `seconds`. `going_speed` is its speed with nothing held, and `over` how far over the
 * floor it is. */
flight_move_t flight_step(flight_t *flight, const flight_wish_t *wish, float going_speed,
                          float over, float seconds);

/* The same on the way down, with no say of the player's: it stops, levels out and comes down. */
flight_move_t flight_land(flight_t *flight, float over, float seconds);

/* Down and standing still. */
bool flight_landed(const flight_t *flight, float over);

/* What the floor below allows: `to` is put back on it, kept under the ceiling, and over no floor
 * kept near `last`, the last point that had one. `over_floor` says whether `floor` is a height. */
void flight_hold(const float from[3], const float last[3], bool over_floor, float floor,
                 float seconds, float to[3]);

/* The turn of a body that leans and has its nose up, as a matrix of three rows and a point, about
 * the point it stands on. It comes before the matrix that puts the body in the world. */
void flight_pose(float nose, float lean, float matrix[12]);

#endif /* SANTA_SLEIGHS_SLEIGH_FLIGHT_H */
