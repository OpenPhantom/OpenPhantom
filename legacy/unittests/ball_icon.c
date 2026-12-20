/* ball_icon.c: the snowball on the status bar, against the real ball_icon.c.
 *
 * It has to stay inside the picture it replaces, be near enough round in a rectangle that is not
 * square, take the picture's alpha and depth, be white where the light falls and dark at its edge,
 * and write nothing for a rectangle with no room in it.
 */
#include "unittest.h"

#include "ball_icon.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static world_tl_vertex_t vertices[BALL_ICON_VERTICES + 1u];

static world_tl_vertex_t corner_at(float x, float y)
{
    world_tl_vertex_t v;

    memset(&v, 0, sizeof v);
    v.sx       = x;
    v.sy       = y;
    v.sz       = 0.25f;
    v.rhw      = 0.5f;
    v.diffuse  = 0x80FFFFFFu;
    v.specular = 0xFF000000u;
    return v;
}

static uint32_t grey(uint32_t argb)
{
    return (((argb >> 16) & 0xFFu) + ((argb >> 8) & 0xFFu) + (argb & 0xFFu)) / 3u;
}

static void test_the_ball(void)
{
    world_tl_vertex_t a = corner_at(100.0f, 50.0f);
    world_tl_vertex_t b = corner_at(180.0f, 110.0f);
    float             left = 1e9f;
    float             right = -1e9f;
    float             top = 1e9f;
    float             bottom = -1e9f;
    uint32_t          brightest = 0;
    uint32_t          darkest = 255u;
    uint32_t          wrong = 0;
    uint32_t          built;
    uint32_t          i;

    ut_section("a ball in an 80 by 60 picture");
    memset(vertices, 0x5A, sizeof vertices);
    built = ball_icon_build(&a, &b, vertices);
    ut_check(built == BALL_ICON_VERTICES && built % 3u == 0u, "every triangle is there");
    ut_check(vertices[BALL_ICON_VERTICES].diffuse == 0x5A5A5A5Au, "and not one more");
    for (i = 0; i < built; ++i) {
        const world_tl_vertex_t *v = &vertices[i];

        left      = fminf(left, v->sx);
        right     = fmaxf(right, v->sx);
        top       = fminf(top, v->sy);
        bottom    = fmaxf(bottom, v->sy);
        brightest = (grey(v->diffuse) > brightest) ? grey(v->diffuse) : brightest;
        darkest   = (grey(v->diffuse) < darkest) ? grey(v->diffuse) : darkest;
        wrong += (v->diffuse >> 24 == 0x80u && v->sz == 0.25f && v->rhw == 0.5f &&
                  v->specular == 0xFF000000u) ? 0u : 1u;
    }
    ut_check(left >= 100.0f && right <= 180.0f && top >= 50.0f && bottom <= 110.0f,
             "it stays inside the picture");
    ut_check(fabsf((right - left) - (bottom - top)) < 0.06f * (bottom - top),
             "it is round, give or take a dent, and not stretched");
    ut_check(bottom - top > 50.0f, "it fills the smaller side");
    ut_check(fabsf((left + right) * 0.5f - 140.0f) < 2.0f &&
                 fabsf((top + bottom) * 0.5f - 80.0f) < 2.0f, "it sits in the middle");
    ut_check(wrong == 0u, "alpha, depth and fog word are the picture's own");
    ut_checkf(brightest > 240u && darkest < 90u, "white in the light, dark at the edge (%u, %u)",
              (unsigned)brightest, (unsigned)darkest);
}

static void test_no_room(void)
{
    world_tl_vertex_t a = corner_at(100.0f, 50.0f);
    world_tl_vertex_t flat = corner_at(180.0f, 50.0f);
    world_tl_vertex_t bad = corner_at(180.0f, 110.0f);
    uint32_t          bits = 0x7FC00000u;

    ut_section("a picture with no room in it");
    memset(vertices, 0x5A, sizeof vertices);
    memcpy(&bad.sx, &bits, sizeof bad.sx);
    ut_check(ball_icon_build(&a, &flat, vertices) == 0u, "a flat one gets no ball");
    ut_check(ball_icon_build(&a, &bad, vertices) == 0u, "nor does one without a real corner");
    ut_check(vertices[0].diffuse == 0x5A5A5A5Au, "and nothing is written");
}

int main(void)
{
    test_the_ball();
    test_no_room();
    return ut_summary("the snowball on the status bar");
}
