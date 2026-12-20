/* ball_shape.c: the snowball's mesh, against the real ball_shape.c.
 *
 * The ball is drawn over a grenade the engine has already drawn, so it has to be closed, has to
 * face outwards, and may nowhere be thinner than the sphere the grenade fits in. The measure it
 * is scaled by has to refuse vertices it cannot use.
 */
#include "unittest.h"

#include "ball_shape.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static ball_mesh_t mesh;

static float not_a_number(void)
{
    uint32_t bits = 0x7FC00000u;
    float    value;

    memcpy(&value, &bits, sizeof value);
    return value;
}

static float length(const float v[3])
{
    return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}

static void test_vertices(void)
{
    float    least = 10.0f;
    float    most = 0.0f;
    float    tone_least = 10.0f;
    float    tone_most = 0.0f;
    float    off_normal = 0.0f;
    uint32_t i;

    ut_section("the ball's vertices");
    for (i = 0; i < BALL_VERTICES; ++i) {
        float out = length(mesh.position[i]);

        least      = fminf(least, out);
        most       = fmaxf(most, out);
        tone_least = fminf(tone_least, mesh.tone[i]);
        tone_most  = fmaxf(tone_most, mesh.tone[i]);
        off_normal = fmaxf(off_normal, fabsf(length(mesh.normal[i]) - 1.0f));
    }
    ut_check(least >= 1.1199f && most <= 1.2001f, "every vertex stands 1.12 to 1.20 out");
    ut_check(most - least > 0.05f, "and not all alike: the ball is lumpy");
    ut_check(tone_least >= 0.8799f && tone_most <= 1.0001f && tone_most - tone_least > 0.06f,
             "the tones run from 0.88 to 1, uneven as well");
    ut_check(off_normal < 1e-4f, "every normal is a unit vector");
}

/* For each face its plane's distance from the middle, signed by the side its winding faces. */
static void test_faces(void)
{
    float    nearest = 10.0f;
    uint32_t bad = 0;
    uint32_t i;

    ut_section("the ball's faces");
    for (i = 0; i < BALL_INDICES; i += 3u) {
        const float *a = mesh.position[mesh.index[i] % BALL_VERTICES];
        const float *b = mesh.position[mesh.index[i + 1u] % BALL_VERTICES];
        const float *c = mesh.position[mesh.index[i + 2u] % BALL_VERTICES];
        float        u[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] };
        float        v[3] = { c[0] - a[0], c[1] - a[1], c[2] - a[2] };
        float        n[3] = { u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2],
                              u[0] * v[1] - u[1] * v[0] };
        float        size = length(n);

        bad += (mesh.index[i] >= BALL_VERTICES || mesh.index[i + 1u] >= BALL_VERTICES ||
                mesh.index[i + 2u] >= BALL_VERTICES || !(size > 1e-4f)) ? 1u : 0u;
        nearest = fminf(nearest, (n[0] * a[0] + n[1] * a[1] + n[2] * a[2]) / size);
    }
    ut_check(bad == 0u, "every index names a vertex and no face is empty");
    ut_check(nearest >= 1.0f,
             "every face is wound outwards and stands at least 1 from the middle, so the ball "
             "hides a sphere of radius 1");
}

/* A closed surface: every directed edge has its opposite exactly once. */
static void test_closed(void)
{
    static uint8_t edges[BALL_VERTICES][BALL_VERTICES];
    uint32_t       open = 0;
    uint32_t       i;
    uint32_t       j;

    memset(edges, 0, sizeof edges);
    for (i = 0; i < BALL_INDICES; i += 3u) {
        for (j = 0; j < 3u; ++j) {
            ++edges[mesh.index[i + j]][mesh.index[i + (j + 1u) % 3u]];
        }
    }
    for (i = 0; i < BALL_VERTICES; ++i) {
        for (j = 0; j < BALL_VERTICES; ++j) {
            open += (edges[i][j] > 1u || edges[i][j] != edges[j][i]) ? 1u : 0u;
        }
    }
    ut_check(open == 0u, "the ball is closed: every edge is shared by two faces");
}

static void test_measure(void)
{
    float points[4][3] = {
        { 1.0f, 2.0f, 3.0f }, { 3.0f, 2.0f, 3.0f }, { 2.0f, 2.5f, 3.0f }, { 2.0f, 1.5f, 3.0f }
    };
    float middle[3] = { 0 };
    float radius = 0.0f;

    ut_section("the measure of the grenade's mesh");
    ut_check(ball_shape_measure((const float (*)[3])points, 4u, middle, &radius),
             "four points can be measured");
    ut_near(middle[0], 2.0, 1e-6, "the middle is the box's, in x");
    ut_near(middle[1], 2.0, 1e-6, "in y");
    ut_near(middle[2], 3.0, 1e-6, "and in z");
    ut_near(radius, 1.0, 1e-6, "the radius reaches the furthest point");
    ut_check(!ball_shape_measure((const float (*)[3])points, 0u, middle, &radius),
             "no points are refused");
    ut_check(!ball_shape_measure((const float (*)[3])points, 1u, middle, &radius),
             "and so is one point, which has no size");
    points[2][1] = not_a_number();
    ut_check(!ball_shape_measure((const float (*)[3])points, 4u, middle, &radius),
             "and a vertex that is not a number");
}

int main(void)
{
    ball_shape_build(&mesh);
    test_vertices();
    test_faces();
    test_closed();
    test_measure();
    return ut_summary("the snowball's mesh");
}
