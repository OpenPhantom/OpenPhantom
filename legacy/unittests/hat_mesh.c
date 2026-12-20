/* hat_mesh.c: the Santa hat's mesh, against the real hat_mesh.c and hat_shape.c.
 *
 * The tube has to rise off the brim, fold over above the head and hang out beside and behind it
 * where a camera high above and behind the player can see the fold and the bobble, without the
 * hanging part sinking into the head; it has to taper and never swell, and the whole hat has to
 * stay within its triangle budget. The heads here are made up. None of it needs a game.
 */
#include "unittest.h"

#include "hat_mesh.h"
#include "hat_shape.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static const float IDENTITY[12] = { 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0 };
static const float UP[3]        = { 0.0f, 0.0f, 1.0f };
static const float FORWARD[3]   = { 0.0f, 1.0f, 0.0f };

static hat_mesh_t  mesh;
static hat_spine_t spine;
static hat_style_t standard;

static float not_a_number(void)
{
    uint32_t bits = 0x7FC00000u;
    float    value;

    memcpy(&value, &bits, sizeof value);
    return value;
}

/* The hat and its curve in the standard style, the hat as it was first played. */
static bool build(const hat_anchor_t *a, const float up[3], const float forward[3])
{
    return hat_build(a, up, forward, &standard, &mesh);
}

static bool curve(const hat_anchor_t *a, const float up[3], const float forward[3])
{
    return hat_spine(a, up, forward, &standard, &spine);
}

static float dot(const float a[3], const float b[3])
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

/* How far `p` stands from the head's up axis through the anchor's centre. */
static float off_axis(const float p[3], const hat_anchor_t *a, const float up[3])
{
    float q[3] = { p[0] - a->centre[0], p[1] - a->centre[1], p[2] - a->centre[2] };
    float along = dot(q, up);

    return sqrtf(fmaxf(0.0f, dot(q, q) - along * along));
}

/* A box head, 0.16 wide, 0.12 deep, from z 0.7 to 0.88, with points on its sides at every tenth
 * of its height. */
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

static void tilt_about_x(float degrees, float m[12])
{
    float r = degrees * 3.14159265f / 180.0f;

    memcpy(m, IDENTITY, 12 * sizeof(float));
    m[4] = cosf(r);
    m[5] = sinf(r);
    m[7] = -sinf(r);
    m[8] = cosf(r);
}

static void check_counts(const hat_anchor_t *a)
{
    bool     in_range = true;
    bool     finite = true;
    bool     unit = true;
    uint32_t i;

    ut_check(build(a, UP, FORWARD), "a hat is built on a measured head");
    ut_check(mesh.vertex_count == HAT_VERTICES && HAT_VERTICES == 127u, "a hat is 127 vertices");
    ut_check(mesh.index_count == HAT_INDICES && HAT_TRIANGLES == 192u,
             "and 192 triangles, within the budget of about 200");
    for (i = 0; i < mesh.index_count; ++i) {
        in_range = in_range && mesh.index[i] < mesh.vertex_count;
    }
    ut_check(in_range, "every index names a vertex of the hat");
    for (i = 0; i < mesh.vertex_count; ++i) {
        const float *p = mesh.position[i];

        finite = finite && isfinite(p[0]) && isfinite(p[1]) && isfinite(p[2]) &&
                 isfinite(mesh.tone[i]);
        unit = unit && fabsf(sqrtf(dot(mesh.normal[i], mesh.normal[i])) - 1.0f) < 1e-4f;
    }
    ut_check(finite, "every vertex is a finite point with a finite tone");
    ut_check(unit, "every normal is unit length");
}

static void check_brim(const hat_anchor_t *a)
{
    float    widest = 0.0f;
    float    lowest = 1e9f;
    bool     closed = true;
    uint32_t i;

    for (i = 0; i < 6u * HAT_SEGMENTS; ++i) {
        widest = fmaxf(widest, off_axis(mesh.position[i], a, UP));
    }
    for (i = 0; i < mesh.vertex_count; ++i) {
        lowest = fminf(lowest, mesh.position[i][2]);
    }
    /* The brim's top inner ring is its fourth (3 * HAT_SEGMENTS on); the tube's first ring
     * follows the brim's six. */
    for (i = 0; i < HAT_SEGMENTS; ++i) {
        const float *brim = mesh.position[3u * HAT_SEGMENTS + i];
        const float *tube = mesh.position[6u * HAT_SEGMENTS + i];

        closed = closed && fabsf(brim[0] - tube[0]) < 1e-6f && fabsf(brim[1] - tube[1]) < 1e-6f &&
                 fabsf(brim[2] - tube[2]) < 1e-6f;
    }
    ut_near(widest, 1.1 * a->radius, 1e-4, "the brim reaches 10% past the tube");
    ut_check(closed, "the tube's base and the brim's inner edge are the same eight points");
    ut_check(lowest >= a->centre[2] - 0.3f * a->height - 1e-5f,
             "the hat sinks into the head by no more than 30% of the head's height");
}

static void check_fold(const hat_anchor_t *a)
{
    const float *tip = spine.centre[HAT_TUBE_RINGS - 1u];
    float        clear = (1.0f + HAT_HEAD_CLEARANCE) * a->radius;
    float        highest = -1e9f;
    bool         outside = true;
    bool         tapers = true;
    uint32_t     i;

    ut_section("the fold");
    ut_check(curve(a, UP, FORWARD), "a measured head gives the tube's curve");
    for (i = 0; i < HAT_TUBE_RINGS; ++i) {
        highest = fmaxf(highest, spine.centre[i][2]);
        if (i >= HAT_FOLD_END_RING) {
            outside = outside && off_axis(spine.centre[i], a, UP) >= clear;
        }
        if (i > 0u) {
            tapers = tapers && spine.radius[i] <= spine.radius[i - 1u];
        }
    }
    ut_check(highest > a->centre[2] + a->radius, "the fold rises above the head's top by more "
             "than the hat's radius");
    ut_check(tip[2] < highest - 0.5f * a->radius, "the tip hangs well below the fold's top");
    ut_check(tip[2] >= spine.centre[0][2], "and no lower than the brim's top");
    ut_check(outside, "the end of the fold and every ring after it, the tip included, stand "
             "clear of the head by the margin");
    ut_check(off_axis(tip, a, UP) >= 1.3f * a->radius,
             "seen from above, the tip hangs at least 1.3 R out from the head's axis");
    ut_check(off_axis(spine.bobble, a, UP) >= 1.3f * a->radius, "and so does the bobble");
    ut_check(tip[1] < 0.0f && tip[0] < 0.0f && -tip[1] > -tip[0],
             "it hangs mostly behind the head and a little to the character's left (-x)");
    ut_check(tapers, "the tube's radius never grows along the curve");
    ut_near(spine.radius[0], a->radius, 1e-6, "it starts at the hat's radius");
    ut_near(spine.radius[HAT_TUBE_RINGS - 1u], 0.2 * a->radius, 1e-5,
            "and ends at a fifth of it");
    ut_near(spine.bobble_radius, 0.28 * a->radius, 1e-6, "the bobble is 0.28 R");
}

static void check_tone(void)
{
    float    least = 2.0f;
    float    most = 0.0f;
    bool     plain = true;
    uint32_t i;

    for (i = 6u * HAT_SEGMENTS; i < 6u * HAT_SEGMENTS + HAT_TUBE_RINGS * HAT_SEGMENTS; ++i) {
        least = fminf(least, mesh.tone[i]);
        most = fmaxf(most, mesh.tone[i]);
    }
    for (i = 0; i < mesh.vertex_count; ++i) {
        bool tube = i >= 6u * HAT_SEGMENTS &&
                    i <= 6u * HAT_SEGMENTS + HAT_TUBE_RINGS * HAT_SEGMENTS;   /* and its cap */

        plain = plain && (tube || (mesh.tone[i] == 1.0f && mesh.white[i] != 0u));
    }
    ut_check(least < 0.6f, "the underside of the fold is shaded below 60%");
    ut_check(most > 1.05f, "and its top lifted above the plain colour");
    ut_check(plain, "the brim and the bobble are plain bright white");
}

static void check_build(void)
{
    float        head[64][3];
    hat_anchor_t a;
    uint32_t     n = box_head(head);

    ut_section("the hat");
    (void)hat_anchor_from_head(head, n, UP, &a);
    check_counts(&a);
    check_brim(&a);
    check_fold(&a);
    check_tone();
}

/* The same box head leaned 25 degrees in its own frame, with the up axis its rest chain gives. */
static void check_leaned(void)
{
    float        head[64][3];
    float        leaned[64][3];
    float        rest[12];
    float        up[3];
    float        forward[3];
    float        top;
    float        highest = -1e9f;
    hat_anchor_t a;
    uint32_t     n = box_head(head);
    uint32_t     i;

    ut_section("a leaned head");
    tilt_about_x(25.0f, rest);
    for (i = 0; i < n; ++i) {
        leaned[i][0] = dot(head[i], &rest[0]);
        leaned[i][1] = dot(head[i], &rest[3]);
        leaned[i][2] = dot(head[i], &rest[6]);
    }
    ut_check(hat_axes((const float (*)[12])rest, 1, up, forward) &&
                 hat_anchor_from_head(leaned, n, up, &a) && build(&a, up, forward) &&
                 curve(&a, up, forward),
             "a hat is built on a head that leans in its own frame");
    top = dot(a.centre, up);
    for (i = 0; i < mesh.vertex_count; ++i) {
        highest = fmaxf(highest, dot(mesh.position[i], up));
    }
    ut_check(highest > top + a.radius, "it still rises above the head's top along its own up");
    ut_check(dot(spine.centre[HAT_TUBE_RINGS - 1u], up) >= dot(spine.centre[0], up),
             "its tip hangs no lower than its brim along that up");
    ut_check(off_axis(spine.centre[HAT_TUBE_RINGS - 1u], &a, up) >= 1.3f * a.radius,
             "and 1.3 R out from that axis");
}

static void check_long_head(void)
{
    const float  head[4][3] = {
        { -0.3f, 0.0f, 0.0f }, { 0.3f, 0.0f, 0.0f }, { 0.0f, 0.3f, 1.8f }, { 0.0f, -0.3f, 1.8f }
    };
    hat_anchor_t a;
    float        lowest = 1e9f;
    uint32_t     i;

    ut_section("a long head");
    ut_check(hat_anchor_from_head(head, 4, UP, &a) && build(&a, UP, FORWARD),
             "a head 1.8 units long gets a hat");
    for (i = 0; i < mesh.vertex_count; ++i) {
        lowest = fminf(lowest, mesh.position[i][2]);
    }
    ut_near(lowest, 1.8 - 0.8 * a.radius, 1e-4,
            "and it sinks by 0.8 of its radius, not 30% of the head");
}

static void check_refusals(void)
{
    float        head[64][3];
    hat_anchor_t a;
    hat_anchor_t bad;

    ut_section("anchors that carry no hat");
    (void)hat_anchor_from_head(head, box_head(head), UP, &a);
    bad = a;
    bad.radius = not_a_number();
    ut_check(!build(&bad, UP, FORWARD) && !curve(&bad, UP, FORWARD),
             "a radius that is not a number builds nothing");
    bad = a;
    bad.radius = 0.0f;
    ut_check(!build(&bad, UP, FORWARD), "a radius of zero builds nothing");
    bad = a;
    bad.height = 0.0f;
    ut_check(!build(&bad, UP, FORWARD), "a head of no height builds nothing");
    bad = a;
    bad.centre[1] = not_a_number();
    ut_check(!build(&bad, UP, FORWARD), "a centre that is not a number builds nothing");
    ut_check(!build(&a, UP, UP), "a forward along up builds nothing");
}

int main(void)
{
    hat_style_default(&standard);
    check_build();
    check_leaned();
    check_long_head();
    check_refusals();
    return ut_summary("hat mesh");
}
