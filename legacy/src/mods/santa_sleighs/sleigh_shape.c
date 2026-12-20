/* sleigh_shape.c: see sleigh_shape.h. */
#include "sleigh_shape.h"

#include "common/solid_shape.h"

#include <math.h>

#define PI             3.14159265f
#define ROD_SIDES      5u
#define ARC_PIECES     7u
#define CURL_PIECES    5u
#define BELLS          5u
#define STRUTS         3u

const float SLEIGH_PAINT[SLEIGH_PAINTS][3] = {
    { 196.0f, 18.0f, 30.0f }, { 112.0f, 10.0f, 22.0f }, { 240.0f, 190.0f, 58.0f },
    { 22.0f, 124.0f, 54.0f }, { 246.0f, 246.0f, 250.0f }, { 40.0f, 94.0f, 206.0f },
    { 148.0f, 98.0f, 54.0f }
};

/* A side from the back to the front: how far along, where its lower and upper edge are in heights
 * of the body, and how wide the body is there. */
typedef struct station {
    float along;
    float low;
    float high;
    float wide;
} station_t;

#define STATIONS 9u
static const station_t STATION[STATIONS] = {
    { 0.00f, 0.22f, 1.46f, 0.92f }, { 0.07f, 0.08f, 1.43f, 0.96f },
    { 0.18f, 0.00f, 1.24f, 1.00f }, { 0.32f, 0.00f, 1.03f, 1.00f },
    { 0.50f, 0.00f, 0.95f, 1.00f }, { 0.68f, 0.00f, 0.98f, 0.98f },
    { 0.82f, 0.05f, 1.12f, 0.93f }, { 0.93f, 0.24f, 1.36f, 0.87f },
    { 1.00f, 0.52f, 1.58f, 0.82f }
};

/* The body in numbers the pieces below all need. */
typedef struct body {
    const sleigh_cut_t *cut;
    float               height;
    float               length;
    float               wall;    /* how thick a side is */
    float               rod;     /* the radius of the gold rods */
} body_t;

static void corner(const body_t *b, uint32_t at, float side, float inward, bool high, float lift,
                   float out[3])
{
    const station_t *s = &STATION[at];

    out[0] = b->cut->middle + side * (b->cut->half * s->wide - inward);
    out[1] = b->cut->back + b->length * s->along;
    out[2] = b->cut->bottom + b->height * (high ? s->high : s->low) + lift;
}

static void face(solid_list_t *list, float a[3], float b[3], float c[3], float d[3], bool turn,
                 uint32_t paint)
{
    float q[4][3];
    int   k;

    for (k = 0; k < 3; ++k) {
        q[0][k] = a[k];
        q[1][k] = turn ? d[k] : b[k];
        q[2][k] = c[k];
        q[3][k] = turn ? b[k] : d[k];
    }
    solid_quad(list, (const float (*)[3])q, paint);
}

static void sides(solid_list_t *list, const body_t *b)
{
    uint32_t i;
    int      half;
    int      inner;

    for (i = 0; i + 1u < STATIONS; ++i) {
        for (half = 0; half < 2; ++half) {
            float side = (half == 0) ? -1.0f : 1.0f;

            for (inner = 0; inner < 2; ++inner) {
                float in = (inner != 0) ? b->wall : 0.0f;
                float p[4][3];

                corner(b, i, side, in, false, 0.0f, p[0]);
                corner(b, i + 1u, side, in, false, 0.0f, p[1]);
                corner(b, i + 1u, side, in, true, 0.0f, p[2]);
                corner(b, i, side, in, true, 0.0f, p[3]);
                face(list, p[0], p[1], p[2], p[3], (half == 0) == (inner == 0),
                     (inner != 0) ? SLEIGH_LINING : SLEIGH_RED);
            }
        }
    }
}

static void floor_and_ends(solid_list_t *list, const body_t *b)
{
    uint32_t i;
    int      inner;
    int      end;

    for (inner = 0; inner < 2; ++inner) {
        float    lift = (inner != 0) ? b->wall : 0.0f;
        uint32_t paint = (inner != 0) ? SLEIGH_LINING : SLEIGH_RED;
        float    p[4][3];

        for (i = 0; i + 1u < STATIONS; ++i) {
            corner(b, i, -1.0f, 0.0f, false, lift, p[0]);
            corner(b, i, 1.0f, 0.0f, false, lift, p[1]);
            corner(b, i + 1u, 1.0f, 0.0f, false, lift, p[2]);
            corner(b, i + 1u, -1.0f, 0.0f, false, lift, p[3]);
            face(list, p[0], p[1], p[2], p[3], inner == 0, paint);
        }
        for (end = 0; end < 2; ++end) {
            uint32_t at = (end == 0) ? 0u : STATIONS - 1u;
            float    back = ((end == 0) ? 1.0f : -1.0f) * lift;
            int      k;

            corner(b, at, -1.0f, 0.0f, false, 0.0f, p[0]);
            corner(b, at, 1.0f, 0.0f, false, 0.0f, p[1]);
            corner(b, at, 1.0f, 0.0f, true, 0.0f, p[2]);
            corner(b, at, -1.0f, 0.0f, true, 0.0f, p[3]);
            for (k = 0; k < 4; ++k) {
                p[k][1] += back;
            }
            face(list, p[0], p[1], p[2], p[3], (end == 0) == (inner != 0), paint);
        }
    }
}

static void rod(solid_list_t *list, const body_t *b, const float from[3], const float to[3])
{
    solid_tube(list, from, to, b->rod, b->rod, ROD_SIDES, SLEIGH_GOLD);
}

/* Gold along the top of the sides and the two ends, with a curl where a side runs out. */
static void rim(solid_list_t *list, const body_t *b)
{
    float    last[2][3];
    uint32_t i;
    int      half;

    for (half = 0; half < 2; ++half) {
        float side = (half == 0) ? -1.0f : 1.0f;
        float round = b->height * 0.17f;
        float from[3];
        float to[3];

        corner(b, 0u, side, b->wall * 0.5f, true, 0.0f, from);
        last[0][0] = from[0];
        for (i = 1; i < STATIONS; ++i) {
            corner(b, i, side, b->wall * 0.5f, true, 0.0f, to);
            rod(list, b, from, to);
            from[0] = to[0];
            from[1] = to[1];
            from[2] = to[2];
        }
        for (i = 1; i <= CURL_PIECES; ++i) {
            float turn = PI * 1.35f * (float)i / (float)CURL_PIECES;

            corner(b, STATIONS - 1u, side, b->wall * 0.5f, true, 0.0f, to);
            to[1] += round * sinf(turn);
            to[2] += round * (1.0f - cosf(turn));
            rod(list, b, from, to);
            from[0] = to[0];
            from[1] = to[1];
            from[2] = to[2];
        }
    }
    for (i = 0; i < 2u; ++i) {
        corner(b, i * (STATIONS - 1u), -1.0f, 0.0f, true, 0.0f, last[0]);
        corner(b, i * (STATIONS - 1u), 1.0f, 0.0f, true, 0.0f, last[1]);
        rod(list, b, last[0], last[1]);
    }
}

/* A runner each side, turned up at the front, on three legs. */
static void runners(solid_list_t *list, const body_t *b)
{
    static const float LEG[STRUTS] = { 0.2f, 0.48f, 0.76f };
    const sleigh_cut_t *cut = b->cut;
    float               round = (cut->bottom + b->height * 0.35f - cut->ground) * 0.5f;
    float               low = cut->ground + b->rod * 1.2f;
    uint32_t            i;
    int                 half;

    for (half = 0; half < 2; ++half) {
        float x = cut->middle + ((half == 0) ? -1.0f : 1.0f) * cut->half * 0.94f;
        float from[3] = { x, cut->back - b->length * 0.04f, low };
        float to[3] = { x, cut->front - round * 0.6f, low };
        float bend = to[1];

        solid_tube(list, from, to, b->rod * 1.2f, b->rod * 1.2f, ROD_SIDES, SLEIGH_GOLD);
        for (i = 1; i <= ARC_PIECES; ++i) {
            float turn = PI * 1.15f * (float)i / (float)ARC_PIECES;

            from[1] = to[1];
            from[2] = to[2];
            to[1] = bend + round * sinf(turn);
            to[2] = low + round * (1.0f - cosf(turn));
            solid_tube(list, from, to, b->rod * 1.2f, b->rod * 1.2f, ROD_SIDES, SLEIGH_GOLD);
        }
        for (i = 0; i < STRUTS; ++i) {
            from[1] = cut->back + b->length * LEG[i];
            from[2] = low;
            to[1] = from[1];
            to[2] = cut->bottom + b->height * 0.06f;
            solid_tube(list, from, to, b->rod, b->rod, ROD_SIDES, SLEIGH_GOLD);
        }
    }
}

/* A row of bells along each side, and a green band behind them. */
static void trimmings(solid_list_t *list, const body_t *b)
{
    const sleigh_cut_t *cut = b->cut;
    uint32_t            i;
    int                 half;

    for (half = 0; half < 2; ++half) {
        float side = (half == 0) ? -1.0f : 1.0f;
        float out = cut->half * 1.002f + b->rod * 0.2f;

        for (i = 0; i < BELLS; ++i) {
            float at[3];

            at[0] = cut->middle + side * (out + b->rod * 0.5f);
            at[1] = cut->back + b->length * (0.22f + 0.105f * (float)i);
            at[2] = cut->bottom + b->height * ((i & 1u) != 0u ? 0.60f : 0.68f);
            solid_ball(list, at, b->height * 0.085f, 1.0f, 6u, 4u, SLEIGH_GOLD);
        }
        {
            float low[3] = { cut->middle + side * out - b->rod * 0.3f,
                             cut->back + b->length * 0.18f, cut->bottom + b->height * 0.72f };
            float high[3] = { cut->middle + side * out + b->rod * 0.3f,
                              cut->back + b->length * 0.68f, cut->bottom + b->height * 0.80f };

            solid_box(list, low, high, SLEIGH_GREEN);
        }
    }
}

static void bench(solid_list_t *list, const body_t *b)
{
    const sleigh_cut_t *cut = b->cut;
    float               low[3] = { cut->middle - cut->half * 0.88f,
                                   cut->back + b->length * 0.07f,
                                   cut->bottom + b->height * 0.08f };
    float               high[3] = { cut->middle + cut->half * 0.88f,
                                    cut->back + b->length * 0.21f,
                                    cut->bottom + b->height * 0.48f };

    solid_box(list, low, high, SLEIGH_GREEN);
    low[2] = high[2];
    high[1] += b->length * 0.01f;
    high[2] += b->height * 0.1f;
    solid_box(list, low, high, SLEIGH_WHITE);
    if (cut->cargo == SLEIGH_SACK_ABOARD) {
        float size = cut->half * 0.5f;
        float at[3] = { cut->middle, cut->back + b->length * 0.14f, high[2] + size * 0.75f };
        float neck[3] = { at[0], at[1], at[2] + size * 0.8f };
        float top[3] = { at[0], at[1], at[2] + size * 1.35f };

        solid_ball(list, at, size, 0.95f, 9u, 6u, SLEIGH_SACK);
        solid_tube(list, neck, top, size * 0.25f, size * 0.5f, 8u, SLEIGH_SACK);
        neck[2] += size * 0.05f;
        top[2] = neck[2] + size * 0.12f;
        solid_tube(list, neck, top, size * 0.36f, size * 0.36f, 8u, SLEIGH_GOLD);
    }
}

static void present(solid_list_t *list, const float low[3], const float high[3], uint32_t kind)
{
    static const uint32_t PAPER[4] = { SLEIGH_GREEN, SLEIGH_WHITE, SLEIGH_BLUE, SLEIGH_RED };
    static const uint32_t RIBBON[4] = { SLEIGH_GOLD, SLEIGH_RED, SLEIGH_WHITE, SLEIGH_GOLD };
    int                   way;
    int                   k;

    solid_box(list, low, high, PAPER[kind % 4u]);
    for (way = 0; way < 2; ++way) {
        float from[3];
        float to[3];

        for (k = 0; k < 3; ++k) {
            float wide = high[k] - low[k];
            float more = (high[2] - low[2]) * 0.03f;

            from[k] = (k == way) ? low[k] + wide * 0.4f : low[k] - more;
            to[k]   = (k == way) ? high[k] - wide * 0.4f : high[k] + more;
        }
        solid_box(list, from, to, RIBBON[kind % 4u]);
    }
}

/* Two rows of four in the bed, no two next to each other alike, and three more on top of them. */
static void heap(solid_list_t *list, const body_t *b)
{
    static const float TALL[4] = { 0.62f, 0.74f, 0.56f, 0.70f };
    const sleigh_cut_t *cut = b->cut;
    float               floor = cut->bottom + b->wall;
    float               room = cut->load_top - floor;
    float               deep = (cut->load_front - cut->load_back) / 4.0f;
    float               wide = cut->half * 0.86f;
    uint32_t            i;

    for (i = 0; i < 8u; ++i) {
        uint32_t row = i / 2u;
        float    low[3];
        float    high[3];

        low[0]  = cut->middle + (((i & 1u) != 0u) ? 0.02f : -0.98f) * wide;
        low[1]  = cut->load_back + deep * ((float)row + 0.04f);
        low[2]  = floor;
        high[0] = low[0] + 0.96f * wide;
        high[1] = low[1] + deep * 0.92f;
        high[2] = floor + room * TALL[(i * 3u + row) % 4u];
        present(list, low, high, i + row);
    }
    for (i = 0; i < 3u; ++i) {
        float low[3];
        float high[3];

        low[0]  = cut->middle + (-0.62f + 0.2f * (float)(i % 2u)) * wide;
        low[1]  = cut->load_back + deep * (0.35f + 1.25f * (float)i);
        low[2]  = floor + room * 0.5f;
        high[0] = low[0] + wide;
        high[1] = low[1] + deep * 0.8f;
        high[2] = cut->load_top - room * 0.07f * (float)((i + 1u) % 2u);
        present(list, low, high, i * 3u + 1u);
    }
}

static void reins(solid_list_t *list, const body_t *b)
{
    int half;

    for (half = 0; half < 2; ++half) {
        float side = (half == 0) ? -1.0f : 1.0f;
        float from[3] = { b->cut->middle + side * b->cut->hand[0], b->cut->hand[1],
                          b->cut->hand[2] };
        float to[3];

        corner(b, STATIONS - 1u, side, b->cut->half * 0.3f, true, 0.0f, to);
        solid_tube(list, from, to, b->rod * 0.5f, b->rod * 0.5f, 4u, SLEIGH_SACK);
    }
}

uint32_t sleigh_shape_build(const sleigh_cut_t *cut, solid_vertex_t *out, bool *whole)
{
    solid_list_t list = { .vertex = out, .room = SLEIGH_VERTICES_MOST };
    body_t       b;

    b.cut    = cut;
    b.height = cut->rail - cut->bottom;
    b.length = cut->front - cut->back;
    b.wall   = cut->half * 0.09f;
    b.rod    = b.height * 0.045f;
    sides(&list, &b);
    floor_and_ends(&list, &b);
    rim(&list, &b);
    runners(&list, &b);
    trimmings(&list, &b);
    if (cut->cargo == SLEIGH_PRESENTS) {
        heap(&list, &b);
    } else {
        bench(&list, &b);
    }
    if (cut->reins) {
        reins(&list, &b);
    }
    *whole = !list.full;
    return list.count;
}
