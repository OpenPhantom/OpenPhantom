/* hat_shape.c: where the Santa hat sits and what it costs each frame, against the real
 * hat_shape.c and hat_frame.c.
 *
 * A hat has to find the top of any head it is handed, whichever way the head's frame leans, and
 * refuse a head it cannot measure; each frame its matrices, light, colour and near drop have to
 * hold their boundaries. The heads here are made up: a box and a low head with nothing in its
 * middle band. The mesh itself is unittests/hat_mesh.c's. None of it needs a game.
 */
#include "unittest.h"

#include "hat_frame.h"
#include "hat_shape.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static const float IDENTITY[12] = { 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0 };
static const float UP[3]        = { 0.0f, 0.0f, 1.0f };

static float not_a_number(void)
{
    uint32_t bits = 0x7FC00000u;
    float    value;

    memcpy(&value, &bits, sizeof value);
    return value;
}

static float dot(const float a[3], const float b[3])
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

/* A head shaped as a box, 0.16 wide, 0.12 deep, standing from z 0.7 to 0.88, with points on its
 * sides at every tenth of its height, so every share of the height holds vertices. */
static uint32_t box_head(float (*out)[3])
{
    uint32_t n = 0;
    int      level;

    for (level = 0; level <= 10; ++level) {
        float z = 0.7f + 0.018f * (float)level;

        out[n][0] = -0.08f; out[n][1] = -0.06f; out[n][2] = z; ++n;
        out[n][0] =  0.08f; out[n][1] = -0.06f; out[n][2] = z; ++n;
        out[n][0] =  0.08f; out[n][1] =  0.06f; out[n][2] = z; ++n;
        out[n][0] = -0.08f; out[n][1] =  0.06f; out[n][2] = z; ++n;
    }
    return n;
}

/* A rotation of `degrees` about x as the engine stores one: rows are the images of the axes. */
static void tilt_about_x(float degrees, float m[12])
{
    float r = degrees * 3.14159265f / 180.0f;

    memcpy(m, IDENTITY, 12 * sizeof(float));
    m[4] = cosf(r);
    m[5] = sinf(r);
    m[7] = -sinf(r);
    m[8] = cosf(r);
}

static void turn_about_z(float degrees, float m[12])
{
    float r = degrees * 3.14159265f / 180.0f;

    memcpy(m, IDENTITY, 12 * sizeof(float));
    m[0] = cosf(r);
    m[1] = sinf(r);
    m[3] = -sinf(r);
    m[4] = cosf(r);
}

static void check_names(void)
{
    char name[0x40];

    ut_section("which node and which model");
    memset(name, 0x5A, sizeof name);
    memcpy(name, "head", 5);
    ut_check(hat_node_is_head(name, sizeof name), "\"head\" with anything after its terminator "
             "is the head");
    ut_check(!hat_node_is_head("Head", 5), "the name is compared exactly, as the engine does");
    ut_check(!hat_node_is_head("head01", 7), "a longer name is not the head");
    ut_check(!hat_node_is_head("neck", 5), "the neck is not the head");
    ut_check(!hat_node_is_head("head", 4), "a name not terminated inside its bound is refused");
    ut_check(!hat_node_is_head(NULL, 64), "no name is not the head");

    ut_check(!hat_model_wears("popgun.3do", 0x24), "the turret wears no hat");
    ut_check(!hat_model_wears("POPGUN.3DO", 0x24), "the skip list ignores case");
    ut_check(!hat_model_wears("sebulpod.3do", 0x24), "a podracer wears no hat");
    ut_check(!hat_model_wears("cortaxi.3do", 0x24), "the taxi wears no hat");
    ut_check(hat_model_wears("obiwan2.3do", 0x24), "Obi-Wan wears one");
    ut_check(hat_model_wears("r2d2.3do", 0x24), "a droid that is a character wears one");
    ut_check(hat_model_wears("popgun.3do2", 0x24), "a longer name is not the skipped one");
    ut_check(hat_model_wears("popgun", 6), "a name cut short by its bound is not the skipped one");
    ut_check(!hat_model_wears(NULL, 0x24), "no name wears no hat");
}

static void check_axes(void)
{
    float rest[3][12];
    float up[3];
    float forward[3];

    ut_section("the up axis from the rest chain");
    memcpy(rest[0], IDENTITY, sizeof rest[0]);
    ut_check(hat_axes(rest, 1, up, forward), "a single upright node gives axes");
    ut_near(up[2], 1.0, 1e-6, "an upright head's up is its own +z");
    ut_near(forward[1], 1.0, 1e-6, "and its forward its own +y");
    ut_check(!hat_axes(rest, 0, up, forward), "an empty chain is refused");
    ut_check(!hat_axes(NULL, 1, up, forward), "no chain is refused");

    /* A head tipped 30 degrees forward about x: world z seen from the head lies along
     * (0, sin 30, cos 30), the transpose of the rotation applied to z. */
    tilt_about_x(30.0f, rest[0]);
    ut_check(hat_axes(rest, 1, up, forward), "a tilted node gives axes");
    ut_near(up[1], 0.5, 1e-5, "a tilt of 30 degrees about x leans the up axis by sin 30");
    ut_near(up[2], 0.8660254, 1e-5, "and keeps cos 30 of it on +z");
    ut_near(dot(up, forward), 0.0, 1e-6, "forward is square to up");

    /* The chain composes root first: a turn about z on the root does not move up at all, while
     * the tilt below it still does. */
    turn_about_z(90.0f, rest[0]);
    tilt_about_x(30.0f, rest[1]);
    ut_check(hat_axes(rest, 2, up, forward), "a two node chain gives axes");
    ut_near(up[1], 0.5, 1e-5, "a turn about z at the root leaves the head's lean alone");
    ut_near(forward[0], 1.0, 1e-5, "and carries the world's +y onto the head's +x");

    memcpy(rest[2], IDENTITY, sizeof rest[2]);
    rest[2][8] = not_a_number();
    ut_check(!hat_axes(&rest[2], 1, up, forward), "a rotation that is not finite is refused");
    memset(rest[2], 0, sizeof rest[2]);
    ut_check(!hat_axes(&rest[2], 1, up, forward), "a rotation of zeros gives no direction");
}

static void check_refusals(void)
{
    float        head[64][3];
    float        tilted[64][3];
    hat_anchor_t b;
    uint32_t     n = box_head(head);
    uint32_t     i;

    ut_section("heads that cannot be measured");
    ut_check(!hat_anchor_from_head(head, 0, UP, &b), "a head with no vertices is refused");
    ut_check(!hat_anchor_from_head(NULL, 4, UP, &b), "a head with no vertex array is refused");
    ut_check(!hat_anchor_from_head(head, HAT_HEAD_MOST_VERTICES + 1u, UP, &b),
             "a head of more vertices than the engine transforms is refused");
    memcpy(tilted, head, sizeof head);
    tilted[5][1] = not_a_number();
    ut_check(!hat_anchor_from_head(tilted, n, UP, &b), "a vertex that is not a number is refused");
    for (i = 0; i < n; ++i) {
        tilted[i][0] = head[i][0];
        tilted[i][1] = head[i][1];
        tilted[i][2] = 0.75f;
    }
    ut_check(!hat_anchor_from_head(tilted, n, UP, &b), "a flat head has no height and is refused");
    for (i = 0; i < n; ++i) {
        tilted[i][0] = 0.0f;
        tilted[i][1] = 0.0f;
        tilted[i][2] = head[i][2];
    }
    ut_check(!hat_anchor_from_head(tilted, n, UP, &b), "a head with no width is refused");
    {
        const float none[3] = { 0.0f, 0.0f, 0.0f };

        ut_check(!hat_anchor_from_head(head, n, none, &b), "an up axis of zeros is refused");
    }
}

static void check_anchor(void)
{
    float        head[64][3];
    float        tilted[64][3];
    float        rest[12];
    float        up[3];
    float        forward[3];
    hat_anchor_t a;
    hat_anchor_t b;
    uint32_t     n = box_head(head);
    uint32_t     i;

    ut_section("where the hat sits");
    ut_check(hat_anchor_from_head(head, n, UP, &a), "a box head is measured");
    ut_near(a.centre[2], 0.88, 1e-5, "the centre stands at the head's highest point");
    ut_near(a.centre[0], 0.0, 1e-5, "on the head's own axis");
    ut_near(a.height, 0.18, 1e-5, "the height runs from the lowest vertex to the highest");
    ut_near(a.radius, 1.08 * 0.1, 1e-5, "the radius is the widest corner, grown by 8%");

    /* The same head leaned 25 degrees in its own frame, with the up axis the rest chain gives:
     * the measurements do not change. */
    tilt_about_x(25.0f, rest);
    for (i = 0; i < n; ++i) {
        float p[3] = { head[i][0], head[i][1], head[i][2] };

        /* Into the leaned frame: the transpose of the rest rotation. */
        tilted[i][0] = dot(p, &rest[0]);
        tilted[i][1] = dot(p, &rest[3]);
        tilted[i][2] = dot(p, &rest[6]);
    }
    ut_check(hat_axes((const float (*)[12])rest, 1, up, forward), "the leaned rest gives axes");
    ut_check(hat_anchor_from_head(tilted, n, up, &b), "the leaned head is measured");
    ut_near(b.height, a.height, 1e-5, "a leaned frame gives the same height");
    ut_near(b.radius, a.radius, 1e-5, "and the same radius");
    ut_near(dot(b.centre, up), 0.88, 1e-5, "and the same top along its own up");
}

/* A head with nothing in its top 45% but one point on the axis, the shape of the pit droid's: a
 * square halfway down and a point at the bottom. */
static void check_sparse_head(void)
{
    const float  head[6][3] = {
        { -0.1f, -0.1f, 0.1f }, { 0.1f, -0.1f, 0.1f }, { 0.1f, 0.1f, 0.1f },
        { -0.1f, 0.1f, 0.1f }, { 0.0f, 0.0f, 0.2f }, { 0.0f, 0.0f, 0.0f }
    };
    hat_anchor_t a;

    ut_section("a head with an empty top");
    ut_check(hat_anchor_from_head(head, 6, UP, &a), "a head whose top is one point is measured");
    ut_near(a.radius, 1.08 * 0.5 * 0.14142136, 1e-4,
            "its radius falls back to half the widest point in the top 60%");
}

static void check_matrices(void)
{
    float a[12];
    float b[12];
    float ab[12];
    float p[3] = { 0.3f, -0.2f, 0.9f };
    float via[3];
    float step[3];
    float once[3];
    float n[3];
    int   i;

    ut_section("the matrices");
    tilt_about_x(40.0f, a);
    a[9] = 1.0f;
    a[10] = 2.0f;
    a[11] = 3.0f;
    turn_about_z(25.0f, b);
    for (i = 0; i < 9; ++i) {
        b[i] *= 1.5f;
    }
    b[9] = -0.5f;
    model_compose(a, b, ab);
    model_transform(b, p, step);
    model_transform(a, step, via);
    model_transform(ab, p, once);
    ut_near(once[0], via[0], 1e-5, "a composed matrix moves a point as the two in turn do (x)");
    ut_near(once[1], via[1], 1e-5, "(y)");
    ut_near(once[2], via[2], 1e-5, "(z)");
    model_transform(IDENTITY, p, once);
    ut_near(once[2], 0.9, 1e-7, "the identity leaves a point where it is");

    ut_check(model_turn(ab, UP, n), "a scaled matrix turns a direction");
    ut_near(sqrtf(dot(n, n)), 1.0, 1e-5, "and the scale is taken out again");
    memset(a, 0, sizeof a);
    ut_check(!model_turn(a, UP, n), "a matrix of zeros gives no direction");
}

static void check_light(void)
{
    const uint32_t grey[3] = { 0xFF808080u, 0xFF808080u, 0x00FFFFFFu };
    const uint32_t never[2] = { 0x00000000u, 0x00FFFFFFu };
    const float    full[3] = { 1.0f, 1.0f, 1.0f };
    const float    over[3] = { 3.0f, 3.0f, 3.0f };
    float          nan_light[3];
    float          light[3];

    ut_section("the light");
    ut_check(model_light(grey, 3, light), "a lit head gives a light");
    ut_near(light[0], 128.0 / 255.0, 1e-6, "words without the full alpha are left out");
    ut_check(!model_light(never, 2, light), "a head the lighting never wrote gives none");
    ut_check(!model_light(grey, 0, light), "an empty array gives none");
    ut_check(!model_light(NULL, 3, light), "no array gives none");

    ut_check(hat_shade(true, full, 1.0f, 1.0f) == 0x00F2F2F2u,
             "white facing the eye in full light is the brim's own white");
    ut_check(hat_shade(false, full, 1.0f, 1.0f) == 0x00C4181Cu,
             "red facing the eye is the tube's red");
    ut_check(hat_shade(true, full, 0.0f, 1.0f) == 0x00919191u,
             "a surface edge on to the eye keeps 60%");
    ut_check(hat_shade(true, full, -1.0f, 1.0f) == 0x00919191u,
             "a surface turned away keeps the same");
    ut_check(hat_shade(true, full, not_a_number(), 1.0f) == 0x00919191u,
             "a facing that is not a number counts as edge on");
    ut_check(hat_shade(true, over, 1.0f, 1.0f) == 0x00F2F2F2u, "light over 1 is held at 1");
    nan_light[0] = nan_light[1] = nan_light[2] = not_a_number();
    ut_check(hat_shade(true, nan_light, 1.0f, 1.0f) == 0u, "light that is not a number is dark");
    ut_check(hat_shade(false, full, 1.0f, 0.5f) == 0x00620C0Eu,
             "a tone of one half halves the colour, the underside of the fold");
    ut_check(hat_shade(true, full, 1.0f, 1.15f) == 0x00FFFFFFu,
             "a tone above 1 lifts it, held at 255");
    ut_check(hat_shade(true, full, 1.0f, not_a_number()) == 0x00F2F2F2u &&
                 hat_shade(true, full, 1.0f, 0.0f) == 0x00F2F2F2u,
             "a tone that is not a positive number leaves the colour as it is");
}

static void check_keep(void)
{
    const uint16_t index[10] = { 0, 1, 2, 1, 2, 3, 0, 2, 9, 3 };
    float          depth[4] = { 0.5f, 2.0f, 2.0f, 0.49f };
    uint16_t       out[10];
    uint32_t       kept;

    ut_section("the near drop");
    kept = model_keep(index, 6, depth, 4, 0.5f, out);
    ut_check(kept == 3u && out[0] == 0u && out[2] == 2u,
             "a triangle at exactly the nearest depth is kept and one nearer is dropped");
    ut_check(model_keep(&index[6], 3, depth, 4, 0.5f, out) == 0u,
             "an index past the hat's vertices drops its triangle");
    ut_check(model_keep(index, 5, depth, 4, 0.5f, out) == 3u,
             "a trailing part triangle is ignored");
    depth[1] = not_a_number();
    ut_check(model_keep(index, 10, depth, 4, 0.5f, out) == 0u,
             "a depth that is not a number drops its triangles");
    ut_check(model_keep(index, 0, depth, 4, 0.5f, out) == 0u, "no indices keep nothing");
}

int main(void)
{
    check_names();
    check_axes();
    check_anchor();
    check_refusals();
    check_sparse_head();
    check_matrices();
    check_light();
    check_keep();
    return ut_summary("hat shape");
}
