/* snow_field.c: the arithmetic of snow mode, against the real module.
 *
 * The flakes have to stay in the box around the eye whatever the step and wherever the eye goes,
 * a flake has to land on the screen at the size and opacity it is given, and the floor ramp has
 * to give nothing to a wall and everything to a floor. The projection and the fog word they stand
 * on are checked in world_project.c. None of that needs a game.
 */
#include "unittest.h"

#include "snow_field.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static snow_field_t field;

/* A camera at the origin looking along +y, with x to the right and z up: the identity. */
static const float LOOK_ALONG_Y[12] = { 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0 };

static float not_a_number(void)
{
    uint32_t bits = 0x7FC00000u;
    float    value;

    memcpy(&value, &bits, sizeof value);
    return value;
}

static float infinity(void)
{
    uint32_t bits = 0x7F800000u;
    float    value;

    memcpy(&value, &bits, sizeof value);
    return value;
}

static world_view_t plain_view(void)
{
    world_view_t view;

    memset(&view, 0, sizeof view);
    memcpy(view.m, LOOK_ALONG_Y, sizeof view.m);
    view.focal       = 500.0f;
    view.centre_x    = 320.0f;
    view.centre_y    = 240.0f;
    view.z_scale     = 0.5f;
    view.z_greater   = true;
    view.clip_left   = 0.0f;
    view.clip_top    = 0.0f;
    view.clip_right  = 640.0f;
    view.clip_bottom = 480.0f;
    return view;
}

static bool inside_box(const snow_field_t *f, const float eye[3])
{
    uint32_t i;

    for (i = 0; i < f->count; ++i) {
        const snow_flake_t *k = &f->flakes[i];

        if (!(k->x >= eye[0] - SNOW_BOX_HALF_WIDTH && k->x < eye[0] + SNOW_BOX_HALF_WIDTH &&
              k->y >= eye[1] - SNOW_BOX_HALF_WIDTH && k->y < eye[1] + SNOW_BOX_HALF_WIDTH &&
              k->z >= eye[2] - SNOW_BOX_BELOW && k->z < eye[2] + SNOW_BOX_ABOVE)) {
            return false;
        }
    }
    return true;
}

static void test_wrap(void)
{
    float tiny;

    ut_section("the positive modulo");
    ut_near(snow_wrap(3.0f, 0.0f, 10.0f), 3.0f, 1e-6, "a value inside the range is left alone");
    ut_near(snow_wrap(10.0f, 0.0f, 10.0f), 0.0f, 1e-6, "the top of the range wraps to the bottom");
    ut_near(snow_wrap(25.0f, 0.0f, 10.0f), 5.0f, 1e-5, "two whole steps above come back");
    ut_near(snow_wrap(-0.5f, 0.0f, 10.0f), 9.5f, 1e-5,
            "a negative distance wraps to the top, not to a negative remainder");
    ut_near(snow_wrap(-10.0f, 0.0f, 10.0f), 0.0f, 1e-6, "a whole step below lands on the bottom");
    ut_near(snow_wrap(-7.0f, -10.0f, 4.0f), -7.0f, 1e-6, "a range below zero works the same");
    tiny = snow_wrap(-1e-9f, 0.0f, 10.0f);
    ut_check(tiny >= 0.0f && tiny < 10.0f,
             "a distance a hair below zero stays inside the range after the add rounds up");
    ut_near(snow_wrap(not_a_number(), 2.0f, 10.0f), 2.0f, 0.0, "NaN lands on the bottom");
    ut_near(snow_wrap(infinity(), 2.0f, 10.0f), 2.0f, 0.0, "infinity lands on the bottom");
    ut_near(snow_wrap(5.0f, 2.0f, 0.0f), 2.0f, 0.0, "an empty range answers its bottom");
}

static void test_field(void)
{
    float    eye[3] = { 100.0f, -40.0f, 7.0f };
    float    far_eye[3] = { -5000.0f, 12345.0f, -300.0f };
    float    bad_eye[3] = { 0.0f, 0.0f, 0.0f };
    uint32_t i;
    float    before;
    float    fall;

    ut_section("the field around the eye");
    snow_field_seed(&field, 700u, eye, 1u);
    ut_check(field.count == 700u, "the field holds the number asked for");
    ut_check(inside_box(&field, eye), "every seeded flake starts inside the box");
    snow_field_seed(&field, SNOW_FIELD_MAX_FLAKES + 1u, eye, 1u);
    ut_check(field.count == SNOW_FIELD_MAX_FLAKES, "one past the most is held to the most");

    snow_field_seed(&field, 700u, eye, 2u);
    for (i = 0; i < 600u; ++i) {
        snow_field_step(&field, eye, 0.1f);
    }
    ut_check(inside_box(&field, eye), "a minute of falling leaves every flake inside the box");

    snow_field_step(&field, far_eye, 0.016f);
    ut_check(inside_box(&field, far_eye),
             "an eye that jumps a long way takes every flake with it in one step");

    before = field.flakes[0].z;
    snow_field_step(&field, far_eye, 0.0f);
    ut_near(field.flakes[0].z, before, 0.0, "a zero step moves nothing");
    snow_field_step(&field, far_eye, not_a_number());
    ut_near(field.flakes[0].z, before, 0.0, "a NaN step moves nothing");
    snow_field_step(&field, far_eye, -1.0f);
    ut_near(field.flakes[0].z, before, 0.0, "a negative step moves nothing");

    field.flakes[0].z = far_eye[2];
    fall = field.flakes[0].fall;
    snow_field_step(&field, far_eye, 0.5f);
    ut_near(field.flakes[0].z, far_eye[2] - fall * 0.5f, 1e-4,
            "a flake away from the bottom falls its own speed times the step");
    ut_check(fall >= 0.35f && fall <= 0.6f, "a flake falls between 0.35 and 0.6 units a second");

    bad_eye[1] = not_a_number();
    snow_field_seed(&field, 700u, bad_eye, 1u);
    ut_check(field.count == 0u, "an eye that is not a number seeds nothing");
}

static void test_fade(void)
{
    float        eye[3] = { 0.0f, 0.0f, 0.0f };
    snow_flake_t flake;

    ut_section("the fade at the box's edge");
    memset(&flake, 0, sizeof flake);
    ut_near(snow_flake_edge_fade(&flake, eye), 1.0, 1e-6, "a flake at the eye is fully visible");
    flake.x = SNOW_BOX_HALF_WIDTH;
    ut_near(snow_flake_edge_fade(&flake, eye), 0.0, 1e-6, "a flake at the side is invisible");
    flake.x = SNOW_BOX_HALF_WIDTH - 0.5f;
    ut_near(snow_flake_edge_fade(&flake, eye), 0.5, 1e-5, "half a unit inside is half visible");
    flake.x = 0.0f;
    flake.z = -SNOW_BOX_BELOW;
    ut_near(snow_flake_edge_fade(&flake, eye), 0.0, 1e-6, "a flake at the bottom is invisible");
    flake.z = SNOW_BOX_ABOVE - 0.25f;
    ut_near(snow_flake_edge_fade(&flake, eye), 0.25, 1e-5, "a quarter unit under the top shows");
}

static void test_cover(void)
{
    float up_normal[3] = { 0.0f, 0.0f, 2.0f };
    float corner[3] = { 0.0f, 0.0f, 0.0f };
    float above[3] = { 0.0f, 0.0f, 1.0f };
    float below[3] = { 0.0f, 0.0f, -1.0f };
    float flat[3] = { 0.0f, 0.0f, 0.0f };
    float bad[3] = { 0.0f, 0.0f, 0.0f };

    ut_section("which faces carry snow");
    ut_near(snow_floor_cover(0.20f, 0.7f), 0.0, 1e-6, "a face 78 degrees from flat carries none");
    ut_check(snow_floor_cover(0.21f, 1.0f) > 0.0f, "just past that it starts to carry some");
    ut_near(snow_floor_cover(0.30f, 1.0f), 0.5, 1e-5, "half way up the ramp is half covered");
    ut_near(snow_floor_cover(0.42f, 0.7f), 0.7, 1e-5, "a bank 65 degrees from flat is fully covered");
    ut_near(snow_floor_cover(1.0f, 0.7f), 0.7, 1e-6, "a flat floor carries the full strength");
    ut_near(snow_floor_cover(0.0f, 1.0f), 0.0, 0.0, "a wall carries none");
    ut_near(snow_floor_cover(-1.0f, 1.0f), 0.0, 0.0, "a ceiling carries none");
    ut_near(snow_floor_cover(not_a_number(), 1.0f), 0.0, 0.0, "a NaN normal carries none");
    ut_near(snow_floor_cover(1.0f, not_a_number()), 0.0, 0.0, "a NaN strength gives none");
    ut_near(snow_floor_cover(1.0f, 2.0f), 1.0, 0.0, "a strength above 1 is held to 1");
    ut_near(snow_floor_cover(1.0f, 0.0f), 0.0, 0.0, "a strength of 0 gives none");

    ut_near(snow_face_up(up_normal, corner, above), 1.0, 1e-6,
            "a floor seen from above faces up, and a normal longer than 1 is made unit");
    ut_near(snow_face_up(up_normal, corner, below), -1.0, 1e-6,
            "the same face seen from below is its underside");
    ut_near(snow_face_up(flat, corner, above), SNOW_FACE_UNUSABLE, 0.0,
            "a zero normal is no direction");
    bad[2] = not_a_number();
    ut_near(snow_face_up(bad, corner, above), SNOW_FACE_UNUSABLE, 0.0,
            "a NaN normal is no direction");
    ut_near(snow_floor_cover(SNOW_FACE_UNUSABLE, 1.0f), 0.0, 0.0,
            "and no direction carries no snow");

    ut_check(snow_floor_tint(0x00808080u, 1.0f) == 0xFFA0A0A0u,
             "a mid grey light is a quarter brighter, fully opaque");
    ut_check(snow_floor_tint(0x00F0F0F0u, 0.5f) == 0x80FFFFFFu,
             "a bright light is held at 255, and half cover is alpha 128");
    ut_check(snow_floor_tint(0x00102030u, 0.0f) == 0x0014283Cu,
             "no cover is alpha 0, and each byte is raised by its own quarter");
    ut_check(snow_floor_tint(0xFF000000u, 1.0f) == 0xFF000000u,
             "the light's own alpha byte plays no part and a black light stays black");
}

static void test_quad(void)
{
    world_view_t      view = plain_view();
    float             eye[3] = { 0.0f, 0.0f, 0.0f };
    snow_flake_t      flake;
    world_tl_vertex_t out[6];
    uint32_t          n;
    uint32_t          i;
    bool              inside = true;

    ut_section("one flake on the screen");
    memset(&flake, 0, sizeof flake);
    flake.y      = 3.0f;
    flake.radius = 0.012f;
    n = snow_flake_quad(&view, &flake, eye, 0.0f, 0.85f, 4.0f, 1.0f, 0xFFFFFFu, out);
    ut_check(n == 6u, "a flake straight ahead is two triangles");
    for (i = 0; i < n; ++i) {
        inside = inside && out[i].sx >= view.clip_left && out[i].sx <= view.clip_right &&
                 out[i].sy >= view.clip_top && out[i].sy <= view.clip_bottom;
    }
    ut_check(inside, "every corner is inside the clip rectangle");
    ut_near(out[1].sx - out[5].sx, 2.0 * 2.0, 1e-4,
            "500 * 0.012 / 3 is two pixels of radius, inside the four allowed");
    ut_check((out[0].diffuse >> 24) == 217u, "0.85 of full opacity is alpha 217");
    ut_check((out[0].diffuse & 0xFFFFFFu) == 0xFFFFFFu, "the colour is written as given");
    ut_check(out[0].specular == 0xFF000000u, "without vertex fog the specular word is clear");
    ut_near(out[0].sz, 0.5f / 3.0f, 1e-6, "every corner has the flake's own depth");
    n = snow_flake_quad(&view, &flake, eye, 0.0f, 0.85f, 4.0f, 1.5f, 0xFFFFFFu, out);
    ut_near(out[1].sx - out[5].sx, 2.0 * 3.0, 1e-4,
            "FlakeSize 1.5 makes the same flake three pixels of radius");
    n = snow_flake_quad(&view, &flake, eye, 0.0f, 0.85f, 4.0f, 3.0f, 0xFFFFFFu, out);
    ut_near(out[1].sx - out[5].sx, 2.0 * 4.0, 1e-4,
            "and FlakeSize 3 still stops at the largest radius it is given");

    flake.y = 0.8f;
    n = snow_flake_quad(&view, &flake, eye, 0.0f, 1.0f, 4.0f, 1.0f, 0xFFFFFFu, out);
    ut_check(n == 6u && (out[0].diffuse >> 24) == 128u,
             "half way through the near fade is half visible");
    flake.y = 0.5f;
    ut_check(snow_flake_quad(&view, &flake, eye, 0.0f, 1.0f, 4.0f, 1.0f, 0xFFFFFFu, out) == 0u,
             "a flake nearer than 0.6 is not drawn");
    flake.y = -3.0f;
    ut_check(snow_flake_quad(&view, &flake, eye, 0.0f, 1.0f, 4.0f, 1.0f, 0xFFFFFFu, out) == 0u,
             "a flake behind the eye is not drawn");
    flake.y = 3.0f;
    ut_check(snow_flake_quad(&view, &flake, eye, 2.5f, 1.0f, 4.0f, 1.0f, 0xFFFFFFu, out) == 0u,
             "a flake beyond the fog's far end is not drawn");
    flake.x = 1.919f;   /* 320 + 500 * 1.919 / 3 = 639.8, a radius over the right edge */
    ut_check(snow_flake_quad(&view, &flake, eye, 0.0f, 1.0f, 4.0f, 1.0f, 0xFFFFFFu, out) == 0u,
             "a flake not wholly inside the clip rectangle is left out");
    flake.x = 0.0f;
    flake.radius = 1.0f;
    n = snow_flake_quad(&view, &flake, eye, 0.0f, 1.0f, 4.0f, 1.0f, 0xFFFFFFu, out);
    ut_check(n == 6u && fabsf((out[1].sx - out[5].sx) - 8.0f) < 1e-4f,
             "a big flake close by is held to the largest radius");
}

int main(void)
{
    test_wrap();
    test_field();
    test_fade();
    test_cover();
    test_quad();
    return ut_summary("snow field");
}
