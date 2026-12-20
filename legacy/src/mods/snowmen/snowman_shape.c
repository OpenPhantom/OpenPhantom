/* snowman_shape.c: see snowman_shape.h. */
#include "snowman_shape.h"

#include <math.h>
#include <stddef.h>

/* The three balls: the height of the middle, and the radius. Each sinks into the one under it. */
#define BOTTOM_Z   0.170f
#define BOTTOM_R   0.195f
#define MIDDLE_Z   0.405f
#define MIDDLE_R   0.145f
#define HEAD_Z     0.600f
#define HEAD_R     0.108f

#define NECK_Z     0.512f
#define BRIM_Z     0.675f
#define CROWN_TOP  0.800f

#define EYE_R      0.015f
#define BUTTON_R   0.016f

/* A lump of coal on the front of a ball, `sideways` and `up` in radians from straight ahead. */
static void coal(solid_list_t *list, float ball_z, float ball_r, float sideways, float up,
                 float radius)
{
    const float at[3] = { ball_r * cosf(up) * cosf(sideways), ball_r * cosf(up) * sinf(sideways),
                          ball_z + ball_r * sinf(up) };

    solid_ball(list, at, radius, 1.0f, 6u, 4u, SNOWMAN_COAL);
}

static void face(solid_list_t *list, bool near)
{
    const float nose[3] = { HEAD_R * 0.90f, 0.0f, HEAD_Z };
    const float tip[3] = { HEAD_R * 0.90f + 0.105f, 0.0f, HEAD_Z - 0.012f };
    int         i;

    coal(list, HEAD_Z, HEAD_R, -0.36f, 0.30f, EYE_R);
    coal(list, HEAD_Z, HEAD_R, 0.36f, 0.30f, EYE_R);
    solid_tube(list, nose, tip, 0.019f, 0.0f, near ? 8u : 5u, SNOWMAN_CARROT);
    for (i = -2; near && i <= 2; ++i) {
        coal(list, HEAD_Z, HEAD_R, 0.20f * (float)i, -0.42f + 0.05f * (float)(i * i),
             EYE_R * 0.62f);
    }
}

/* One arm, a stick with two twigs, on the side `side` says. */
static void arm(solid_list_t *list, float side, bool near)
{
    const float shoulder[3] = { 0.0f, side * MIDDLE_R * 0.85f, MIDDLE_Z + 0.030f };
    const float fork[3] = { 0.030f, side * 0.265f, MIDDLE_Z + 0.105f };
    const float hand[3] = { 0.045f, side * 0.335f, MIDDLE_Z + 0.165f };
    const float thumb[3] = { 0.075f, side * 0.315f, MIDDLE_Z + 0.105f };

    solid_tube(list, shoulder, fork, 0.011f, 0.008f, near ? 6u : 4u, SNOWMAN_WOOD);
    solid_tube(list, fork, hand, 0.008f, 0.004f, near ? 6u : 4u, SNOWMAN_WOOD);
    if (near) {
        solid_tube(list, fork, thumb, 0.007f, 0.003f, 5u, SNOWMAN_WOOD);
    }
}

static void scarf(solid_list_t *list, uint32_t sides)
{
    const float under[3] = { 0.0f, 0.0f, NECK_Z - 0.024f };
    const float middle[3] = { 0.0f, 0.0f, NECK_Z };
    const float over[3] = { 0.0f, 0.0f, NECK_Z + 0.024f };
    const float knot[3] = { 0.098f, 0.045f, NECK_Z - 0.006f };
    const float end[3] = { 0.150f, 0.066f, NECK_Z - 0.150f };

    solid_tube(list, under, middle, 0.104f, 0.116f, sides, SNOWMAN_SCARF);
    solid_tube(list, middle, over, 0.116f, 0.098f, sides, SNOWMAN_SCARF);
    solid_tube(list, knot, end, 0.022f, 0.030f, 6u, SNOWMAN_SCARF);
}

/* A top hat with a band in the scarf's colour. */
static void hat(solid_list_t *list, uint32_t sides)
{
    const float low[3] = { 0.0f, 0.0f, BRIM_Z };
    const float brim[3] = { 0.0f, 0.0f, BRIM_Z + 0.012f };
    const float band[3] = { 0.0f, 0.0f, BRIM_Z + 0.040f };
    const float top[3] = { 0.0f, 0.0f, CROWN_TOP };

    solid_tube(list, low, brim, 0.128f, 0.128f, sides, SNOWMAN_COAL);
    solid_tube(list, brim, band, 0.082f, 0.082f, sides, SNOWMAN_SCARF);
    solid_tube(list, band, top, 0.078f, 0.086f, sides, SNOWMAN_COAL);
}

uint32_t snowman_shape_build(bool near, solid_vertex_t *out, bool *whole)
{
    static const float BALLS[3][2] = {
        { BOTTOM_Z, BOTTOM_R }, { MIDDLE_Z, MIDDLE_R }, { HEAD_Z, HEAD_R }
    };
    solid_list_t   list = { .vertex = out, .room = SNOWMAN_VERTICES_MOST };
    const uint32_t sides = near ? 14u : 8u;
    int            i;

    for (i = 0; i < 3; ++i) {
        const float middle[3] = { 0.0f, 0.0f, BALLS[i][0] };

        solid_ball(&list, middle, BALLS[i][1], 0.95f, sides, near ? 9u : 5u, SNOWMAN_SNOW);
    }
    face(&list, near);
    arm(&list, 1.0f, near);
    arm(&list, -1.0f, near);
    scarf(&list, sides);
    hat(&list, sides);
    for (i = -1; near && i <= 1; ++i) {
        coal(&list, MIDDLE_Z, MIDDLE_R, 0.0f, 0.02f + 0.42f * (float)i, BUTTON_R);
    }
    *whole = !list.full;
    return list.count;
}
