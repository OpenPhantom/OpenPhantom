/* cane_shape.c: the candy cane's triangles, against the real cane_shape.c.
 *
 * It has to fit the blade it stands for, keep its thickness all the way, face outwards, carry both
 * colours in about equal parts, never write past its buffer, and give nothing for a blade that is
 * switched off. The blade here is Obi-Wan's in size, standing along z.
 */
#include "unittest.h"

#include "cane_shape.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define HILT   0.055f
#define TIP    0.481f
#define RADIUS 0.015f

static solid_vertex_t vertices[CANE_VERTICES_MOST + 1u];

static void blade(float corner[4][3], float tip)
{
    static const float FULL[4][3] = {
        { -0.012f, 0.0f, HILT }, { 0.012f, 0.0f, HILT }, { -0.006f, 0.0f, TIP },
        { 0.006f, 0.0f, TIP }
    };

    memcpy(corner, FULL, sizeof FULL);
    corner[2][2] = tip;
    corner[3][2] = tip;
}

static uint32_t build(float tip, uint32_t stripes, bool hooked)
{
    const cane_style_t style = { RADIUS, stripes, hooked };
    float              corner[4][3];

    blade(corner, tip);
    memset(vertices, 0x5A, sizeof vertices);
    return cane_shape_build((const float (*)[3])corner, &style, vertices);
}

static bool guard_stands(void)
{
    solid_vertex_t untouched;

    memset(&untouched, 0x5A, sizeof untouched);
    return memcmp(&vertices[CANE_VERTICES_MOST], &untouched, sizeof untouched) == 0;
}

static float highest(uint32_t count)
{
    float    most = -1e9f;
    uint32_t i;

    for (i = 0; i < count; ++i) {
        most = fmaxf(most, vertices[i].position[2]);
    }
    return most;
}

static float area(const solid_vertex_t *v)
{
    float a[3];
    float b[3];
    float c[3];
    int   k;

    for (k = 0; k < 3; ++k) {
        a[k] = v[1].position[k] - v[0].position[k];
        b[k] = v[2].position[k] - v[0].position[k];
    }
    c[0] = a[1] * b[2] - a[2] * b[1];
    c[1] = a[2] * b[0] - a[0] * b[2];
    c[2] = a[0] * b[1] - a[1] * b[0];
    return 0.5f * sqrtf(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]);
}

static void test_a_straight_one(void)
{
    uint32_t count = build(TIP, 8u, false);
    uint32_t wrong = 0;
    uint32_t inwards = 0;
    uint32_t mixed = 0;
    float    stripe = 0.0f;
    float    white = 0.0f;
    uint32_t i;

    ut_section("a straight cane");
    ut_check(count > 0u && count % 3u == 0u && count <= CANE_VERTICES_MOST && guard_stands(),
             "whole triangles, inside the buffer");
    for (i = 0; i < count; ++i) {
        const solid_vertex_t *v = &vertices[i];
        float                out = sqrtf(v->position[0] * v->position[0] +
                                         v->position[1] * v->position[1]);

        wrong += (v->position[2] >= HILT - 0.0001f && v->position[2] <= TIP + 0.0001f &&
                  out <= RADIUS + 0.0001f) ? 0u : 1u;
        inwards += (v->position[0] * v->normal[0] + v->position[1] * v->normal[1] >= -0.0001f)
                       ? 0u : 1u;
    }
    ut_check(wrong == 0u, "from the hilt to the tip and no thicker than asked");
    ut_check(inwards == 0u, "every side faces outwards");
    for (i = 0; i + 2u < count; i += 3u) {
        float size = area(&vertices[i]);

        mixed += (vertices[i].paint == vertices[i + 1u].paint &&
                  vertices[i].paint == vertices[i + 2u].paint) ? 0u : 1u;
        stripe += vertices[i].paint ? size : 0.0f;
        white += vertices[i].paint ? 0.0f : size;
    }
    ut_check(mixed == 0u, "one colour a triangle");
    ut_checkf(stripe > 0.40f * (stripe + white) && stripe < 0.60f * (stripe + white),
              "about as much stripe as white (%.2f)", (double)(stripe / (stripe + white)));
    ut_checkf(stripe + white > 0.9f * 6.2832f * RADIUS * (TIP - HILT),
              "and no piece of the stick is missing (%.4f)", (double)(stripe + white));
}

static void test_a_hooked_one(void)
{
    uint32_t count = build(TIP, 8u, true);
    float    widest = 0.0f;
    float    hangs = 1e9f;
    uint32_t i;

    ut_section("a hooked cane");
    ut_check(count > 0u && count <= CANE_VERTICES_MOST && guard_stands(), "inside the buffer");
    ut_checkf(fabsf(highest(count) - (TIP + RADIUS)) < 0.003f,
              "its highest point is where the blade ends (%.3f)", (double)highest(count));
    for (i = 0; i < count; ++i) {
        if (vertices[i].position[0] > 0.09f) {
            hangs = fminf(hangs, vertices[i].position[2]);
        }
        widest = fmaxf(widest, vertices[i].position[0]);
    }
    ut_checkf(widest > 0.11f && widest < 0.16f, "it bends over to one side (%.3f)",
              (double)widest);
    ut_check(hangs < TIP - 0.05f, "and the end hangs down");
}

static void test_the_limits(void)
{
    const cane_style_t style = { RADIUS, 8u, true };
    float              corner[4][3];
    uint32_t           bits = 0x7FC00000u;
    uint32_t           count;

    ut_section("limits");
    count = build(TIP, 0u, true);
    ut_check(count == build(TIP, CANE_STRIPES_LEAST, true),
             "fewer stripes than the least is the least");
    ut_check(build(TIP, 1000u, true) <= CANE_VERTICES_MOST && guard_stands(),
             "a thousand stripes stay in the buffer");
    ut_check(build(HILT, 8u, true) == 0u, "a blade in its hilt gives nothing");
    count = build(HILT + 0.1f, 8u, true);
    ut_check(count > 0u && highest(count) < HILT + 0.1f + RADIUS,
             "one part of the way out is as long as the blade is");
    blade(corner, TIP);
    memcpy(&corner[2][0], &bits, sizeof bits);
    ut_check(cane_shape_build((const float (*)[3])corner, &style, vertices) == 0u,
             "a corner that is no number gives nothing");
    blade(corner, TIP);
    memcpy(corner[1], corner[0], sizeof corner[1]);
    ut_check(cane_shape_build((const float (*)[3])corner, &style, vertices) > 0u,
             "a strip without a width still gets a cane");
}

int main(void)
{
    test_a_straight_one();
    test_a_hooked_one();
    test_the_limits();
    return ut_summary("the candy cane's shape");
}
