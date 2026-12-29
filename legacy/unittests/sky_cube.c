/* sky_cube.c: the sky's geometry maths, checked without a camera.
 *
 * Three things here decide whether a sky looks like a sky. Which way each face points, because a
 * face built backwards shows the picture mirrored and no other check here would
 * say so. The cut against the plane in front of the eye, which runs on every quad of every frame
 * and whose mistakes are holes at the edge of the picture. And the half texel the
 * corners are pulled in by, without which the faces show a hairline where they meet.
 */
#include "unittest.h"

#include "sky_camera.h"
#include "sky_cube.h"

#include <math.h>
#include <string.h>

static sky_corner_t corner(float x, float y, float z)
{
    sky_corner_t c;

    memset(&c, 0, sizeof c);
    c.at[0] = x;
    c.at[1] = y;
    c.at[2] = z;
    return c;
}

/* The middle of a face, where its direction is the axis it is named for. */
static void middle_of(sky_face_t face, float *out)
{
    sky_cube_direction(face, 0.5f, 0.5f, out);
}

int main(void)
{
    sky_corner_t in[4];
    sky_corner_t out[SKY_CUBE_CLIPPED_MAX];
    sky_view_t   view;
    float        at[3];
    float        other[3];
    float        camera[3];
    float        x = 0.0f;
    float        y = 0.0f;
    float        rhw = 0.0f;
    uint32_t     count;

    ut_section("which way each face points");
    middle_of(SKY_FACE_NORTH, at);
    ut_check(at[0] == 0.0f && at[1] == 1.0f && at[2] == 0.0f, "north is the engine's own forward");
    middle_of(SKY_FACE_EAST, at);
    ut_check(at[0] == 1.0f && at[1] == 0.0f && at[2] == 0.0f, "east is to its right");
    middle_of(SKY_FACE_SOUTH, at);
    ut_check(at[0] == 0.0f && at[1] == -1.0f && at[2] == 0.0f, "south is behind it");
    middle_of(SKY_FACE_WEST, at);
    ut_check(at[0] == -1.0f && at[1] == 0.0f && at[2] == 0.0f, "west is to its left");
    middle_of(SKY_FACE_UP, at);
    ut_check(at[2] == 1.0f, "up is up");
    middle_of(SKY_FACE_DOWN, at);
    ut_check(at[2] == -1.0f, "and down is down");

    ut_section("and which way up each one is");
    sky_cube_direction(SKY_FACE_NORTH, 0.5f, 0.0f, at);
    ut_check(at[2] > 0.0f, "the top of a side face is the top of the sky");
    sky_cube_direction(SKY_FACE_NORTH, 1.0f, 0.5f, at);
    ut_check(at[0] > 0.0f, "and its right hand side is to the east");
    sky_cube_direction(SKY_FACE_EAST, 1.0f, 0.5f, at);
    sky_cube_direction(SKY_FACE_SOUTH, 0.0f, 0.5f, other);
    ut_check(fabsf(at[0] - other[0]) < 0.001f && fabsf(at[1] - other[1]) < 0.001f,
             "the faces meet: east's right edge is south's left edge");
    sky_cube_direction(SKY_FACE_UP, 0.5f, 0.0f, at);
    ut_check(at[1] > 0.0f, "the top of the upward face is north, so it lies the way a map does");

    ut_section("the seam inset");
    ut_check(sky_cube_inset_uv(0.0f, 256u) > 0.0f && sky_cube_inset_uv(0.0f, 256u) < 0.01f,
             "the left edge samples half a texel in, not off the picture");
    ut_check(sky_cube_inset_uv(1.0f, 256u) < 1.0f && sky_cube_inset_uv(1.0f, 256u) > 0.99f,
             "and the right edge half a texel back from the far side");
    ut_check(sky_cube_inset_uv(0.5f, 256u) > 0.499f && sky_cube_inset_uv(0.5f, 256u) < 0.501f,
             "the middle of a face stays in the middle");
    ut_check(sky_cube_inset_uv(0.25f, 0u) == 0.25f,
             "a face with no picture is left alone, since there is nothing to sample");

    ut_section("the cut against the near plane");
    in[0] = corner(-1.0f, 1.0f, 0.0f);
    in[1] = corner(1.0f, 1.0f, 0.0f);
    in[2] = corner(1.0f, 2.0f, 1.0f);
    in[3] = corner(-1.0f, 2.0f, 1.0f);
    ut_check(sky_cube_clip_near(in, 4u, out) == 4u, "a quad wholly in front is passed through");

    in[0] = corner(-1.0f, -1.0f, 0.0f);
    in[1] = corner(1.0f, -1.0f, 0.0f);
    in[2] = corner(1.0f, -2.0f, 1.0f);
    in[3] = corner(-1.0f, -2.0f, 1.0f);
    ut_check(sky_cube_clip_near(in, 4u, out) == 0u, "a quad wholly behind is dropped");

    in[0] = corner(-1.0f, -1.0f, 0.0f);
    in[1] = corner(1.0f, -1.0f, 0.0f);
    in[2] = corner(1.0f, 1.0f, 0.0f);
    in[3] = corner(-1.0f, 1.0f, 0.0f);
    count = sky_cube_clip_near(in, 4u, out);
    ut_check(count == 4u, "a quad across the plane comes back with four corners");
    ut_check(out[0].at[1] > 0.0f && out[1].at[1] > 0.0f && out[2].at[1] > 0.0f &&
             out[3].at[1] > 0.0f, "and every one of them is in front of the eye");

    ut_section("a cut corner carries its share of the face");
    in[0] = corner(0.0f, -1.0f, 0.0f);
    in[0].u = 0.0f;
    in[1] = corner(1.0f, -1.0f, 0.0f);
    in[1].u = 1.0f;
    in[2] = corner(1.0f, 1.0f, 0.0f);
    in[2].u = 1.0f;
    in[3] = corner(0.0f, 1.0f, 0.0f);
    in[3].u = 0.0f;
    count = sky_cube_clip_near(in, 4u, out);
    ut_check(count == 4u, "the quad comes back whole");
    ut_check(out[0].u >= 0.0f && out[0].u <= 1.0f && out[1].u >= 0.0f && out[1].u <= 1.0f,
             "and a corner made by the cut stays on its own face");

    ut_section("the turn and the projection");
    memset(&view, 0, sizeof view);
    view.rotation[0] = 1.0f;
    view.rotation[4] = 1.0f;
    view.rotation[8] = 1.0f;
    view.focal_px = 400.0f;
    view.centre_x = 320.0f;
    view.centre_y = 240.0f;
    middle_of(SKY_FACE_NORTH, at);
    sky_camera_rotate(&view, at, camera);
    ut_check(camera[0] == 0.0f && camera[1] == 1.0f && camera[2] == 0.0f,
             "an unturned camera leaves a direction alone");
    sky_camera_project(&view, camera, &x, &y, &rhw);
    ut_check(x == 320.0f && y == 240.0f && rhw == 1.0f,
             "straight ahead lands on the centre of the picture");
    at[0] = 1.0f;
    at[1] = 1.0f;
    at[2] = 1.0f;
    sky_camera_rotate(&view, at, camera);
    sky_camera_project(&view, camera, &x, &y, &rhw);
    ut_check(x == 720.0f, "a direction to the right lands to the right by the focal length");
    ut_check(y == -160.0f, "and one that is up lands above the centre");

    return ut_summary("sky cube");
}
