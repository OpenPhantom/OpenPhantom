/* world_project.c: the engine's projection, against the real common/world_project.c.
 *
 * The projection has to put a point where bapvrt_projectVertex (0x0041AF30) puts it under both
 * depth compares, the fog word has to be the engine's, and the eye has to come back out of any
 * invertible camera transform. snow_mode draws its flakes with these and santa_hats its hats.
 * None of it needs a game.
 */
#include "unittest.h"

#include "common/world_project.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* A camera at the origin looking along +y, with x to the right and z up: the identity. */
static const float LOOK_ALONG_Y[12] = { 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0 };

static float not_a_number(void)
{
    uint32_t bits = 0x7FC00000u;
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

static void test_camera(void)
{
    /* A camera turned 90 degrees about z and standing at (3, -2, 1). A world point p is taken to
     * the camera as R (p - eye); with the engine's layout out[i] = m[i]x + m[3+i]y + m[6+i]z +
     * m[9+i], column j of R is m[3j..3j+2] and the translation is -R eye. */
    const float eye[3] = { 3.0f, -2.0f, 1.0f };
    float       m[12] = { 0, -1, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0 };
    float       found[3];
    float       camera[3];
    int         i;

    ut_section("the camera transform and the eye");
    for (i = 0; i < 3; ++i) {
        m[9 + i] = -(m[i] * eye[0] + m[3 + i] * eye[1] + m[6 + i] * eye[2]);
    }
    ut_check(world_eye_from_view(m, found), "an invertible transform gives an eye");
    ut_near(found[0], eye[0], 1e-5, "the eye's x comes back");
    ut_near(found[1], eye[1], 1e-5, "the eye's y comes back");
    ut_near(found[2], eye[2], 1e-5, "the eye's z comes back");
    world_to_camera(m, eye, camera);
    ut_near(fabsf(camera[0]) + fabsf(camera[1]) + fabsf(camera[2]), 0.0, 1e-5,
            "the eye goes to the camera's origin");

    m[0] = 2.0f;   /* scaled, no longer a rotation: Cramer's rule does not care */
    for (i = 0; i < 3; ++i) {
        m[9 + i] = -(m[i] * eye[0] + m[3 + i] * eye[1] + m[6 + i] * eye[2]);
    }
    ut_check(world_eye_from_view(m, found) && fabsf(found[0] - eye[0]) < 1e-4f &&
                 fabsf(found[1] - eye[1]) < 1e-4f,
             "a transform that is not a pure rotation still gives its eye");

    memset(m, 0, sizeof m);
    ut_check(!world_eye_from_view(m, found), "a transform that cannot be inverted is refused");
    memcpy(m, LOOK_ALONG_Y, sizeof m);
    m[10] = not_a_number();
    ut_check(!world_eye_from_view(m, found), "a transform holding NaN is refused");
}

static void test_projection(void)
{
    world_view_t      view = plain_view();
    float             camera[3] = { 1.0f, 2.0f, 0.5f };
    world_tl_vertex_t v;

    ut_section("the projection, as 0x0041AF30 has it");
    ut_check(world_project(&view, camera, &v), "a point in front of the camera projects");
    ut_near(v.sx, 570.0, 1e-4, "sx is the centre plus x times focal over depth");
    ut_near(v.sy, 115.0, 1e-4, "sy is the centre minus z times focal over depth");
    ut_near(v.rhw, 0.5, 1e-6, "rhw is one over depth");
    ut_near(v.sz, 0.25, 1e-6, "under GREATER, z is zScale over depth: nearer is larger");
    view.z_greater = false;
    ut_check(world_project(&view, camera, &v), "the same point projects under LESS");
    ut_near(v.sz, 0.75, 1e-6, "under LESS, z is one minus zScale over depth");
    camera[1] = 0.0f;
    ut_check(!world_project(&view, camera, &v), "a point at depth zero is refused, as 0x0041AF36");
    camera[1] = -1.0f;
    ut_check(!world_project(&view, camera, &v), "a point behind the camera is refused");
    camera[1] = not_a_number();
    ut_check(!world_project(&view, camera, &v), "a depth that is not a number is refused");
}

static void test_fog(void)
{
    world_view_t view = plain_view();

    ut_section("the vertex fog word, as 0x0041AF78 to 0x0041AFCF have it");
    ut_check(world_fog_specular(&view, 50.0f) == 0xFF000000u, "without vertex fog nothing fogs");
    view.vertex_fog = true;
    view.fog_near   = 10.0f;
    view.fog_far    = 30.0f;
    view.fog_span   = 20.0f;
    view.fog_peak   = 255.0f;
    ut_check(world_fog_specular(&view, 5.0f) == 0xFF000000u, "nearer than the band is clear");
    ut_check(world_fog_specular(&view, 10.0f) == 0xFF000000u, "the near end itself is clear");
    ut_check(world_fog_specular(&view, 20.0f) == 0x80000000u,
             "half way through the band is half fogged, 127.5 rounded to 128");
    ut_check(world_fog_specular(&view, 30.0f) == 0u, "the far end itself is fully fogged");
    ut_check(world_fog_specular(&view, 30.5f) == 0u, "beyond the far end is fully fogged");
    ut_check(world_fog_specular(&view, not_a_number()) == 0u, "a NaN depth is fully fogged");
    view.fog_span = 0.0f;
    ut_check(world_fog_specular(&view, 20.0f) == 0u, "an empty band fogs everything past near");
}

int main(void)
{
    test_camera();
    test_projection();
    test_fog();
    return ut_summary("world project");
}
