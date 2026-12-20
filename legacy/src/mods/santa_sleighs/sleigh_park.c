/* sleigh_park.c: see sleigh_park.h. */
#include "sleigh_park.h"

#include <math.h>
#include <string.h>

#define HALF_TURN 3.14159265f

/* From the player's own direction, in eighths of a turn. */
static const float SPOT_TURN[SLEIGH_SPOTS] = { 0.0f, 1.0f, -1.0f, 2.0f, -2.0f, 3.0f, -3.0f, 4.0f };

static bool same_floor(const float player[3], float turn, float away, sleigh_floor_fn_t floor,
                       float out[3])
{
    out[0] = player[0] - sinf(turn) * away;
    out[1] = player[1] + cosf(turn) * away;
    out[2] = player[2];
    return floor(out, &out[2]) && fabsf(out[2] - player[2]) <= SLEIGH_SAME_FLOOR;
}

sleigh_place_t sleigh_park_spot(const sleigh_place_t *player, sleigh_floor_fn_t floor)
{
    sleigh_place_t spot = *player;
    float          half[3];
    float          at[3];
    uint32_t       i;

    /* Side on to the player, who then sees all of it. */
    for (i = 0; i < SLEIGH_SPOTS; ++i) {
        float turn = player->turn + SPOT_TURN[i] * HALF_TURN * 0.25f;

        if (same_floor(player->at, turn, SLEIGH_SPOT_AWAY * 0.5f, floor, half) &&
            same_floor(player->at, turn, SLEIGH_SPOT_AWAY, floor, at)) {
            memcpy(spot.at, at, sizeof spot.at);
            spot.turn = turn + HALF_TURN * 0.5f;
            return spot;
        }
    }
    return spot;
}

bool sleigh_park_in_reach(const sleigh_place_t *sleigh, const float player[3])
{
    float x = sleigh->at[0] - player[0];
    float y = sleigh->at[1] - player[1];

    return x * x + y * y <= SLEIGH_REACH * SLEIGH_REACH &&
           fabsf(sleigh->at[2] - player[2]) <= SLEIGH_REACH_UP;
}

sleigh_place_t sleigh_park_between(const sleigh_place_t *from, const sleigh_place_t *to,
                                   float share)
{
    float          part = (share > 0.0f) ? fminf(share, 1.0f) : 0.0f;
    float          round = remainderf(to->turn - from->turn, 2.0f * HALF_TURN);
    sleigh_place_t place;
    int            i;

    for (i = 0; i < 3; ++i) {
        place.at[i] = from->at[i] + (to->at[i] - from->at[i]) * part;
    }
    place.turn = from->turn + round * part;
    return place;
}

sleigh_place_t sleigh_park_of(const float matrix[12])
{
    sleigh_place_t place;

    memcpy(place.at, &matrix[9], sizeof place.at);
    place.turn = atan2f(-matrix[3], matrix[4]);
    return place;
}

void sleigh_park_matrix(const sleigh_place_t *place, float matrix[12])
{
    float c = cosf(place->turn);
    float s = sinf(place->turn);

    memset(matrix, 0, 12u * sizeof matrix[0]);
    matrix[0] = c;
    matrix[1] = s;
    matrix[3] = -s;
    matrix[4] = c;
    matrix[8] = 1.0f;
    memcpy(&matrix[9], place->at, sizeof place->at);
}
