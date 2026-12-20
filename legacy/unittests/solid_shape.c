/* solid_shape.c: the simple bodies and how they are coloured and put on the screen, against the
 * real common/solid_shape.c and common/solid_draw.c.
 *
 * Every body has to be closed as far as its size says, face outwards with a normal of length one,
 * take exactly the corners its macro promises, and stop at the end of its list.
 */
#include "unittest.h"

#include "common/solid_draw.h"
#include "common/solid_shape.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define ROOM 1200u

static solid_vertex_t    vertex[ROOM + 1u];
static world_tl_vertex_t placed[ROOM];

static solid_list_t list_of(uint32_t room)
{
    solid_list_t list = { .vertex = vertex, .room = room };

    memset(vertex, 0x5A, sizeof vertex);
    return list;
}

static float area_of(uint32_t count)
{
    float    sum = 0.0f;
    uint32_t i;

    for (i = 0; i + 2u < count; i += 3u) {
        const float *a = vertex[i].position;
        const float *b = vertex[i + 1u].position;
        const float *c = vertex[i + 2u].position;
        float        u[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] };
        float        v[3] = { c[0] - a[0], c[1] - a[1], c[2] - a[2] };
        float        x = u[1] * v[2] - u[2] * v[1];
        float        y = u[2] * v[0] - u[0] * v[2];
        float        z = u[0] * v[1] - u[1] * v[0];

        sum += 0.5f * sqrtf(x * x + y * y + z * z);
    }
    return sum;
}

/* How many corners have a normal that is not one long or points towards `middle`. */
static uint32_t bad_normals(uint32_t count, const float middle[3])
{
    uint32_t wrong = 0;
    uint32_t i;

    for (i = 0; i < count; ++i) {
        const float *n = vertex[i].normal;
        const float *p = vertex[i].position;
        float        length = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
        float        out = (p[0] - middle[0]) * n[0] + (p[1] - middle[1]) * n[1] +
                    (p[2] - middle[2]) * n[2];

        wrong += (fabsf(length - 1.0f) < 0.01f && out > -0.001f) ? 0u : 1u;
    }
    return wrong;
}

static void test_the_bodies(void)
{
    static const float LOW[3] = { -1.0f, -2.0f, 0.0f };
    static const float HIGH[3] = { 1.0f, 2.0f, 3.0f };
    static const float MIDDLE[3] = { 0.0f, 0.0f, 1.5f };
    static const float FOOT[3] = { 0.0f, 0.0f, 0.0f };
    static const float TOP[3] = { 0.0f, 0.0f, 3.0f };
    solid_list_t       list = list_of(ROOM);

    ut_section("a box, a ball and a tube");
    solid_box(&list, LOW, HIGH, 2u);
    ut_check(list.count == SOLID_BOX_VERTICES && !list.full, "a box takes what its macro says");
    ut_checkf(fabsf(area_of(list.count) - 52.0f) < 0.01f, "its six sides are whole (%.2f)",
              (double)area_of(list.count));
    ut_check(bad_normals(list.count, MIDDLE) == 0u && vertex[0].paint == 2u,
             "facing out, in the paint it was given");

    list = list_of(ROOM);
    solid_ball(&list, MIDDLE, 1.0f, 1.0f, 12u, 8u, 1u);
    ut_check(list.count == SOLID_BALL_VERTICES(12u, 8u), "a ball takes what its macro says");
    ut_checkf(area_of(list.count) > 0.9f * 12.566f && area_of(list.count) < 12.567f,
              "it is closed (%.2f)", (double)area_of(list.count));
    ut_check(bad_normals(list.count, MIDDLE) == 0u, "facing out");

    list = list_of(ROOM);
    solid_tube(&list, FOOT, TOP, 1.0f, 1.0f, 16u, 0u);
    ut_check(list.count == SOLID_TUBE_VERTICES(16u), "a tube takes what its macro says");
    ut_checkf(area_of(list.count) > 0.95f * 25.13f && area_of(list.count) < 25.14f,
              "its side and both ends are whole (%.2f)", (double)area_of(list.count));
    ut_check(bad_normals(list.count, MIDDLE) == 0u, "facing out");

    list = list_of(ROOM);
    solid_tube(&list, FOOT, TOP, 1.0f, 0.0f, 16u, 0u);
    ut_check(list.count <= SOLID_TUBE_VERTICES(16u) && bad_normals(list.count, MIDDLE) == 0u,
             "a point at one end makes a cone, no larger and facing out");
}

static void test_a_full_list(void)
{
    static const float ZERO[3] = { 0.0f, 0.0f, 0.0f };
    static const float ONE[3] = { 1.0f, 1.0f, 1.0f };
    solid_list_t       list = list_of(40u);
    solid_vertex_t     untouched;

    ut_section("a list that is full");
    memset(&untouched, 0x5A, sizeof untouched);
    solid_box(&list, ZERO, ONE, 0u);
    ut_check(!list.full, "one box fits in 40 corners");
    solid_box(&list, ZERO, ONE, 0u);
    ut_check(list.full && list.count <= 40u &&
                 memcmp(&vertex[40], &untouched, sizeof untouched) == 0,
             "the second does not, the list says so and nothing is written past it");
}

static solid_eye_t eye_along_y(void)
{
    solid_eye_t eye;

    memset(&eye, 0, sizeof eye);
    eye.view.m[0] = eye.view.m[4] = eye.view.m[8] = 1.0f;
    eye.view.focal       = 500.0f;
    eye.view.centre_x    = 320.0f;
    eye.view.centre_y    = 240.0f;
    eye.view.z_scale     = 0.5f;
    eye.view.z_greater   = true;
    eye.view.clip_right  = 640.0f;
    eye.view.clip_bottom = 480.0f;
    eye.nearest          = 0.5f;
    return eye;
}

static void test_the_place(void)
{
    static const float PALETTE[2][3] = { { 200.0f, 100.0f, 50.0f }, { 0.0f, 0.0f, 0.0f } };
    static const float CORNER[4][3] = { { -0.1f, 0.0f, -0.1f }, { 0.1f, 0.0f, -0.1f },
                                        { 0.1f, 0.0f, 0.1f }, { -0.1f, 0.0f, 0.1f } };
    solid_look_t look = { .palette = PALETTE, .paints = 2u, .light = { 1.0f, 1.0f, 1.0f } };
    solid_eye_t  eye = eye_along_y();
    float        matrix[12] = { 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 4.0f, 0 };
    solid_list_t list = list_of(ROOM);
    uint32_t     plain;
    uint32_t     i;
    uint32_t     centred = 0;

    ut_section("on the screen");
    solid_quad(&list, CORNER, 0u);
    ut_check(list.count == 6u && solid_draw_place(&eye, matrix, vertex, 6u, &look, placed) == 6u,
             "a piece four units ahead is placed whole");
    for (i = 0; i < 6u; ++i) {
        centred += (fabsf(fabsf(placed[i].sx - 320.0f) - 12.5f) < 0.1f &&
                    fabsf(fabsf(placed[i].sy - 240.0f) - 12.5f) < 0.1f) ? 1u : 0u;
    }
    ut_check(centred == 6u, "round the middle of the picture, as large as it should be");
    plain = placed[0].diffuse;
    ut_check((plain >> 24) == 0xFFu && ((plain >> 16) & 0xFFu) > ((plain >> 8) & 0xFFu) &&
                 ((plain >> 8) & 0xFFu) > (plain & 0xFFu),
             "opaque, in its own colour");
    look.core = 1.0f;
    (void)solid_draw_place(&eye, matrix, vertex, 6u, &look, placed);
    ut_check((placed[0].diffuse & 0xFFu) > (plain & 0xFFu), "a glowing one is whiter");
    look.core = 0.0f;
    look.light[0] = look.light[1] = look.light[2] = 0.3f;
    (void)solid_draw_place(&eye, matrix, vertex, 6u, &look, placed);
    ut_check(((placed[0].diffuse >> 16) & 0xFFu) < ((plain >> 16) & 0xFFu),
             "one in less light is darker");
    matrix[10] = 0.2f;
    ut_check(solid_draw_place(&eye, matrix, vertex, 6u, &look, placed) == 0u,
             "nearer than may be drawn it is left out");
    matrix[10] = -4.0f;
    ut_check(solid_draw_place(&eye, matrix, vertex, 6u, &look, placed) == 0u,
             "and so is one behind the eye");
}

int main(void)
{
    test_the_bodies();
    test_a_full_list();
    test_the_place();
    return ut_summary("the simple bodies");
}
