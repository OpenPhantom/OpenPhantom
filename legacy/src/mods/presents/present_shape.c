/* present_shape.c: see present_shape.h. */
#include "present_shape.h"

#include "present_wrap.h"

#include "common/numeric.h"

#include <math.h>
#include <stddef.h>

#define TWO_PI      6.2831853f

#define AROUND      0.015f      /* paper round the thing, in units */
#define SIDE_LEAST  0.17f
#define TALL_LEAST  0.14f
#define SIDE_MOST   3.0f        /* the longest pickup is 0.62 */

/* The lid, as shares of the box's height and of its shorter side. */
#define LID_TALL    0.26f
#define LID_LIP     0.045f

#define RIBBON_WIDE 0.17f
#define RIBBON_OUT  0.006f      /* in units: how far it stands off the paper */

/* The bow, of the box's shorter side, held between two sizes. */
#define BOW_SHARE   0.42f
#define BOW_LEAST   0.06f
#define BOW_MOST    0.12f

typedef struct box {
    float low[3];
    float high[3];
} box_t;

/* The box the paper makes round `low` to `high`. */
static bool wrap(const float low[3], const float high[3], box_t *box)
{
    int k;

    for (k = 0; k < 3; ++k) {
        float least = (k == 2) ? TALL_LEAST : SIDE_LEAST;
        float size = high[k] - low[k] + 2.0f * AROUND;
        float middle = (low[k] + high[k]) * 0.5f;

        if (!numeric_is_finite(low[k]) || !numeric_is_finite(high[k]) || high[k] < low[k] ||
            size > SIDE_MOST) {
            return false;
        }
        size         = fmaxf(size, least);
        box->low[k]  = middle - size * 0.5f;
        box->high[k] = middle + size * 0.5f;
    }
    /* It stands on the ground the thing lies on, so what it gained goes upwards. */
    box->high[2] += low[2] - AROUND * 0.5f - box->low[2];
    box->low[2]   = low[2] - AROUND * 0.5f;
    box->high[2]  = fmaxf(box->high[2], high[2] + AROUND);
    return true;
}

static void grow(const box_t *from, float sideways, float up, box_t *out)
{
    out->low[0]  = from->low[0] - sideways;
    out->low[1]  = from->low[1] - sideways;
    out->low[2]  = from->low[2];
    out->high[0] = from->high[0] + sideways;
    out->high[1] = from->high[1] + sideways;
    out->high[2] = from->high[2] + up;
}

/* One loop of the bow, a band that leaves the knot, rises and comes back, leaning out at
 * `round`. */
static void loop(solid_list_t *list, const float knot[3], float size, float round)
{
    const float away[2] = { cosf(round), sinf(round) };
    uint32_t    piece;

    for (piece = 0; piece < PRESENT_LOOP_PIECES; ++piece) {
        float    corner[4][3];
        uint32_t i;

        for (i = 0; i < 4u; ++i) {
            float at = TWO_PI * (float)(piece + (i == 1u || i == 2u ? 1u : 0u)) /
                       (float)PRESENT_LOOP_PIECES;
            float along = 0.5f * (1.0f - cosf(at));
            float half = size * 0.24f * (0.35f + 0.65f * along);
            float side = (i < 2u) ? -half : half;

            corner[i][0] = knot[0] + away[0] * along * size - away[1] * side;
            corner[i][1] = knot[1] + away[1] * along * size + away[0] * side;
            corner[i][2] = knot[2] + size * (0.45f * along + 0.30f * sinf(at));
        }
        solid_quad(list, (const float (*)[3])corner, PRESENT_RIBBON);
    }
}

uint32_t present_shape_build(const float low[3], const float high[3], solid_vertex_t *out)
{
    solid_list_t list = { .vertex = out, .room = PRESENT_VERTICES };
    box_t        box;
    box_t        lid;
    box_t        ribbon;
    float        shorter;
    float        half;
    float        bow;
    float        knot[3];
    uint32_t     i;

    if (!wrap(low, high, &box)) {
        return 0u;
    }
    shorter = fminf(box.high[0] - box.low[0], box.high[1] - box.low[1]);
    half    = shorter * RIBBON_WIDE * 0.5f;
    bow     = numeric_clamp(shorter * BOW_SHARE, BOW_LEAST, BOW_MOST);
    solid_box(&list, box.low, box.high, PRESENT_PAPER);
    grow(&box, shorter * LID_LIP, RIBBON_OUT, &lid);
    lid.low[2] = box.high[2] - (box.high[2] - box.low[2]) * LID_TALL;
    solid_box(&list, lid.low, lid.high, PRESENT_PAPER);
    for (i = 0; i < 2u; ++i) {
        grow(&box, shorter * LID_LIP + RIBBON_OUT, 2.0f * RIBBON_OUT, &ribbon);
        ribbon.low[i]  = (box.low[i] + box.high[i]) * 0.5f - half;
        ribbon.high[i] = ribbon.low[i] + 2.0f * half;
        solid_box(&list, ribbon.low, ribbon.high, PRESENT_RIBBON);
    }
    knot[0] = (box.low[0] + box.high[0]) * 0.5f;
    knot[1] = (box.low[1] + box.high[1]) * 0.5f;
    knot[2] = box.high[2] + 2.0f * RIBBON_OUT;
    for (i = 0; i < PRESENT_LOOPS; ++i) {
        loop(&list, knot, bow, TWO_PI * ((float)i + 0.5f) / (float)PRESENT_LOOPS);
    }
    knot[2] += bow * 0.12f;
    solid_ball(&list, knot, bow * 0.26f, 0.8f, PRESENT_KNOT_SIDES, PRESENT_KNOT_RINGS,
               PRESENT_RIBBON);
    return list.count;
}
