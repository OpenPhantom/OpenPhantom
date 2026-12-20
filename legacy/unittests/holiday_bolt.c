/* holiday_bolt.c: the red and green bolts, against the real holiday_bolts sources.
 *
 * The streak has to lie where the engine's lies and no thicker than a bolt. The colour has to stay
 * with a bolt for as long as it flies, change from one to the next, and be given anew to a bolt
 * that takes the place in memory of one that is over. */
#include "unittest.h"

#include "bolt_colour.h"
#include "bolt_shape.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static solid_vertex_t vertex[BOLT_VERTICES + 1u];

static void test_the_streak(void)
{
    static const float LOW[3] = { 0.0f, -0.25f, -0.015f };
    static const float HIGH[3] = { 0.0f, 0.25f, 0.015f };
    static const float LONG[3] = { 0.0f, 5.0f, 0.0f };
    solid_vertex_t     untouched;
    uint32_t           count;
    uint32_t           wrong = 0;
    uint32_t           i;
    float              from = 1e9f;
    float              to = -1e9f;

    ut_section("the streak");
    memset(vertex, 0x5A, sizeof vertex);
    memset(&untouched, 0x5A, sizeof untouched);
    count = bolt_shape_build(LOW, HIGH, vertex);
    ut_check(count > 0u && count % 3u == 0u && count <= BOLT_VERTICES &&
                 memcmp(&vertex[BOLT_VERTICES], &untouched, sizeof untouched) == 0,
             "whole triangles, inside the buffer");
    for (i = 0; i < count; ++i) {
        const float *p = vertex[i].position;

        from = fminf(from, p[1]);
        to = fmaxf(to, p[1]);
        wrong += (sqrtf(p[0] * p[0] + p[2] * p[2]) < 0.02f) ? 0u : 1u;
    }
    ut_check(fabsf(from + 0.25f) < 0.0001f && fabsf(to - 0.25f) < 0.0001f,
             "as long as the engine's");
    ut_check(wrong == 0u, "and as thin as a bolt");
    ut_check(bolt_shape_build(LOW, LONG, vertex) == 0u && bolt_shape_build(HIGH, LOW, vertex) == 0u,
             "none for ends that are no streak");
}

static void test_the_colours(void)
{
    static bolt_colours_t colours;
    uint32_t              wrong = 0;
    uint32_t              i;
    uint32_t              first;

    ut_section("the colours");
    memset(&colours, 0, sizeof colours);
    first = bolt_colour_of(&colours, 0x1000u, 10u);
    ut_check(bolt_colour_of(&colours, 0x2000u, 10u) != first, "the next bolt has the other one");
    for (i = 1; i <= 60u; ++i) {
        wrong += (bolt_colour_of(&colours, 0x1000u, 10u + 16u * i) == first) ? 0u : 1u;
    }
    ut_check(wrong == 0u, "a bolt keeps its own for as long as it flies");
    wrong = 0;
    for (i = 0; i < 8u; ++i) {
        uint32_t now = 5000u + i * 1000u;

        wrong += (bolt_colour_of(&colours, 0x3000u, now) ==
                  bolt_colour_of(&colours, 0x3000u, now + BOLT_GONE_MS + 1u)) ? 1u : 0u;
    }
    ut_check(wrong == 0u, "a new bolt in the place of one that is over has the next one");
    ut_check(bolt_colour_of(&colours, 0u, 1u) == BOLT_RED, "a bolt nothing is known of is red");

    memset(&colours, 0, sizeof colours);
    for (i = 0; i < 4u * BOLTS_MOST; ++i) {
        (void)bolt_colour_of(&colours, 0x1000u + i * 0x40u, 100u + i);
    }
    first = bolt_colour_of(&colours, 0x1000u + (4u * BOLTS_MOST - 1u) * 0x40u, 400u);
    ut_check(first == (4u * BOLTS_MOST - 1u) % 2u,
             "with more bolts than can be told apart the newest still has its own");
    (void)bolt_colour_of(&colours, 0x9000u, 0xFFFFFFF0u);
    first = bolt_colour_of(&colours, 0x9000u, 0xFFFFFFF8u);
    ut_check(bolt_colour_of(&colours, 0x9000u, 8u) == first,
             "and the clock may start again at nothing while it flies");
}

static void test_the_names(void)
{
    char name[32] = "shotred.3do";
    char other[32] = "shotmsl.3do";

    ut_section("which models are bolts");
    ut_check(bolt_model(name, sizeof name), "a blaster's is one");
    ut_check(!bolt_model(other, sizeof other) && !bolt_model("shotred.3do", 11u),
             "a missile is not, and a name without an end is not read past it");
    ut_check(bolt_second_mesh("shot2\0\0", 7u) && !bolt_second_mesh("shot1\0\0", 7u),
             "the second of two streaks is told by its mesh");
}

int main(void)
{
    test_the_streak();
    test_the_colours();
    test_the_names();
    return ut_summary("the holiday bolts");
}
