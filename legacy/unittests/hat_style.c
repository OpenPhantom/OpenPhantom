/* hat_style.c: the four numbers a player tunes the Santa hat with, against the real hat_spine.c
 * and hat_mesh.c.
 *
 * Every setting the Festive rows can write has to give a hat: at each end of each slider, one
 * step past each, and every mix of the ends, the tip stays out of the head, the bobble too, the
 * brim still goes round the head, nothing goes non-finite and the counts never move. The standard
 * has to be the hat as it was first played, and a fold of 0 an upright cone. The head here is
 * made up. None of it needs a game.
 */
#include "unittest.h"

#include "hat_mesh.h"
#include "hat_shape.h"
#include "hat_spine.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static const float UP[3]      = { 0.0f, 0.0f, 1.0f };
static const float FORWARD[3] = { 0.0f, 1.0f, 0.0f };

static hat_mesh_t   mesh;
static hat_spine_t  spine;
static hat_anchor_t anchor;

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

/* How far `p` stands from the head's up axis: +z through the anchor's centre. */
static float off_axis(const float p[3])
{
    float dx = p[0] - anchor.centre[0];
    float dy = p[1] - anchor.centre[1];

    return sqrtf(dx * dx + dy * dy);
}

/* A ball of radius `r` at `p` reaches into the head: within the hat's fitted radius and the
 * margin of the axis, and below the head's top. */
static bool in_head(const float p[3], float r)
{
    return off_axis(p) - r < (1.0f + HAT_HEAD_CLEARANCE) * anchor.radius &&
           p[2] - r < anchor.centre[2];
}

/* A box head, 0.16 wide, 0.12 deep, from z 0.7 to 0.88. */
static void measure_box_head(void)
{
    float    head[44][3];
    uint32_t n = 0;
    int      level;

    for (level = 0; level <= 10; ++level) {
        float z = 0.7f + 0.018f * (float)level;

        head[n][0] = -0.08f; head[n][1] = -0.06f; head[n][2] = z; ++n;
        head[n][0] =  0.08f; head[n][1] = -0.06f; head[n][2] = z; ++n;
        head[n][0] =  0.08f; head[n][1] =  0.06f; head[n][2] = z; ++n;
        head[n][0] = -0.08f; head[n][1] =  0.06f; head[n][2] = z; ++n;
    }
    (void)hat_anchor_from_head(head, n, UP, &anchor);
}

/* Everything a setting must give, or the first thing it does not. NULL when all hold. */
static const char *fault(const hat_style_t *style)
{
    uint32_t tip = HAT_TUBE_RINGS - 1u;
    uint32_t i;

    if (!hat_build(&anchor, UP, FORWARD, style, &mesh) ||
        !hat_spine(&anchor, UP, FORWARD, style, &spine)) {
        return "no hat";
    }
    if (mesh.vertex_count != HAT_VERTICES || mesh.index_count != HAT_INDICES) {
        return "the counts moved";
    }
    for (i = 0; i < mesh.vertex_count; ++i) {
        if (!isfinite(mesh.position[i][0]) || !isfinite(mesh.position[i][1]) ||
            !isfinite(mesh.position[i][2]) || !isfinite(mesh.normal[i][2]) ||
            !isfinite(mesh.tone[i])) {
            return "a vertex is not finite";
        }
    }
    for (i = 1; i < HAT_TUBE_RINGS; ++i) {
        if (spine.radius[i] > spine.radius[i - 1u]) {
            return "the tube swells";
        }
    }
    if (in_head(spine.centre[tip], spine.radius[tip])) {
        return "the tip is in the head";
    }
    if (in_head(spine.bobble, spine.bobble_radius)) {
        return "the bobble is in the head";
    }
    if (spine.brim_radius < anchor.radius) {
        return "the brim no longer goes round the head";
    }
    return NULL;
}

static void check_clamp(void)
{
    hat_style_t style;

    ut_section("the clamp");
    hat_style_default(&style);
    ut_check(style.size == 1.0f && style.fold == 140.0f && style.flop == 0.5f &&
                 style.bobble == 0.28f,
             "the standards are size 1, fold 140, flop 0.5 and bobble 0.28");
    style.size   = 0.45f;
    style.fold   = 181.0f;
    style.flop   = -0.01f;
    style.bobble = 0.61f;
    hat_style_clamp(&style);
    ut_check(style.size == 0.5f && style.fold == 180.0f && style.flop == 0.0f &&
                 style.bobble == 0.6f,
             "one step past each end is held to that end");
    style.size   = not_a_number();
    style.fold   = infinity();
    style.flop   = not_a_number();
    style.bobble = -infinity();
    hat_style_clamp(&style);
    ut_check(style.size == 1.0f && style.fold == 140.0f && style.flop == 0.5f &&
                 style.bobble == 0.28f,
             "a number that is not finite becomes its standard, never an end");
}

static void check_ends(void)
{
    /* Each slider at its least, its most, and one step past each, the others standard. */
    static const struct { int which; float value; const char *what; } ENDS[] = {
        { 0, 0.5f, "size 0.5" },   { 0, 2.0f, "size 2" },
        { 0, 0.45f, "size 0.45" }, { 0, 2.25f, "size 2.25" },
        { 1, 0.0f, "fold 0" },     { 1, 180.0f, "fold 180" },
        { 1, -1.0f, "fold -1" },   { 1, 181.0f, "fold 181" },
        { 2, 0.0f, "flop 0" },     { 2, 1.0f, "flop 1" },
        { 2, -0.01f, "flop -0.01" }, { 2, 1.1f, "flop 1.1" },
        { 3, 0.1f, "bobble 0.1" }, { 3, 0.6f, "bobble 0.6" },
        { 3, 0.09f, "bobble 0.09" }, { 3, 0.65f, "bobble 0.65" }
    };
    uint32_t i;

    ut_section("every slider at its ends and one step past them");
    for (i = 0; i < sizeof ENDS / sizeof ENDS[0]; ++i) {
        hat_style_t style;
        const char *why;
        float      *slot;

        hat_style_default(&style);
        slot = (ENDS[i].which == 0) ? &style.size : (ENDS[i].which == 1) ? &style.fold :
               (ENDS[i].which == 2) ? &style.flop : &style.bobble;
        *slot = ENDS[i].value;
        why = fault(&style);
        ut_checkf(why == NULL, "%s gives a whole hat clear of the head (%s)", ENDS[i].what,
                  (why != NULL) ? why : "all held");
    }
}

static void check_mixes(void)
{
    const float sizes[3] = { HAT_SIZE_LEAST, HAT_SIZE_STANDARD, HAT_SIZE_MOST };
    const float folds[3] = { HAT_FOLD_LEAST, HAT_FOLD_STANDARD, HAT_FOLD_MOST };
    const float flops[3] = { HAT_FLOP_LEAST, HAT_FLOP_STANDARD, HAT_FLOP_MOST };
    const float bobbles[3] = { HAT_BOBBLE_LEAST, HAT_BOBBLE_STANDARD, HAT_BOBBLE_MOST };
    uint32_t    bad = 0;
    uint32_t    k;

    ut_section("every mix of the ends and the standards");
    for (k = 0; k < 81u; ++k) {
        hat_style_t style;

        style.size   = sizes[k % 3u];
        style.fold   = folds[(k / 3u) % 3u];
        style.flop   = flops[(k / 9u) % 3u];
        style.bobble = bobbles[(k / 27u) % 3u];
        if (fault(&style) != NULL) {
            ++bad;
        }
    }
    ut_checkf(bad == 0u, "all 81 mixes give a whole hat clear of the head (%u do not)",
              (unsigned)bad);
}

static void check_shapes(void)
{
    hat_style_t style;
    uint32_t    tip = HAT_TUBE_RINGS - 1u;
    bool        upright = true;
    uint32_t    i;

    ut_section("what the numbers do");
    hat_style_default(&style);
    (void)fault(&style);
    ut_near(off_axis(spine.centre[tip]), 1.835 * anchor.radius, 0.005 * anchor.radius,
            "the standard hangs its tip 1.835 R out, the hat as it was first played");
    ut_near(spine.centre[tip][2] - spine.centre[0][2], 0.4 * anchor.radius, 1e-4,
            "and 0.4 R over the brim's top");

    style.fold = 0.0f;
    (void)fault(&style);
    for (i = 0; i < HAT_TUBE_RINGS; ++i) {
        upright = upright && off_axis(spine.centre[i]) < 1e-4f * anchor.radius &&
                  (i == 0u || spine.centre[i][2] > spine.centre[i - 1u][2]);
    }
    ut_check(upright,
             "a fold of 0 is an upright cone: every ring on the axis, each above the last");

    hat_style_default(&style);
    style.size = 0.5f;
    (void)fault(&style);
    ut_near(spine.brim_radius, anchor.radius, 1e-6,
            "at size 0.5 the brim keeps the fitted radius, so it still goes round the head");
    ut_near(spine.bobble_radius, 0.14 * anchor.radius, 1e-6, "while the rest is halved");

    hat_style_default(&style);
    style.size = 2.0f;
    (void)fault(&style);
    ut_near(spine.brim_radius, 2.0 * anchor.radius, 1e-6, "at size 2 the brim is doubled");

    hat_style_default(&style);
    style.bobble = 0.6f;
    (void)fault(&style);
    ut_near(spine.bobble_radius, 0.6 * anchor.radius, 1e-6,
            "BobbleSize is the bobble's radius in R");
}

int main(void)
{
    measure_box_head();
    check_clamp();
    check_ends();
    check_mixes();
    check_shapes();
    return ut_summary("hat style");
}
