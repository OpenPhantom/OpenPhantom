/* hat_spine.c: see hat_spine.h.
 *
 * Lengths are in units of U, the hat's fitted radius R (the anchor's) times HatSize, so a hat
 * scales with the head it sits on and with the slider. The curve is laid out first in two
 * numbers a point, how far out along the droop and how far up from the brim's top, and only then
 * put into the head's frame.
 */
#include "hat_spine.h"

#include "hat_frame.h"

#include "common/numeric.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define DEGREES 0.01745329f   /* radians in one */

/* Where the hat sits: its brim's foot sinks into the head by 30% of the head's height but never
 * by more than 0.8 R, so a long head (the ronto's runs 1.8 units down its neck) still wears it on
 * top, and the brim's top is 80% of the way back up. HatSize does not move this point. */
#define SINK_SHARE         0.30f
#define SINK_MOST          0.8f
#define BRIM_SHARE         0.8f

/* The fold. Each is one number to tune. */
#define TUBE_RISE          0.8f   /* straight up off the brim first, so the fold clears the head */
#define FOLD_RADIUS        0.65f  /* at the standard 140 degrees the fold ends 1.15 U out */
#define DROOP_TURN_DEGREES 25     /* from straight back toward the character's left, so a camera
                                   * behind the player sees the droop beside the head */
#define TIP_ABOVE_BRIM     0.4f   /* the standard flop ends the standard fold this far over the
                                   * brim's top, in view from above */
#define TIP_TAPER          0.2f   /* the tube's radius at the tip */
#define BOBBLE_HANG        0.15f  /* the bobble's centre, this far past the tip along the curve */
#define FOLD_SAMPLES       5u     /* rings through the fold, 28 degrees apart at the standard */
#define HANG_SAMPLES       8u     /* points along the run past the fold held clear of the head */
#define LIFT_SPARE         0.02f  /* a lift goes this much further, so rounding never leaves a
                                   * point just touching the head */

_Static_assert(2u + FOLD_SAMPLES + 1u == HAT_TUBE_RINGS,
               "the base, the end of the rise, the fold's rings and the tip are the tube's rings");
_Static_assert(1u + FOLD_SAMPLES == HAT_FOLD_END_RING, "the fold's last ring is the one named");

/* The curve in the plane it bends in: out along the droop and up from the brim's top. */
typedef struct curve {
    float out[HAT_TUBE_RINGS];
    float up[HAT_TUBE_RINGS];
    float turn[HAT_TUBE_RINGS];     /* the tangent's angle from up toward the droop, radians */
    float length[HAT_TUBE_RINGS];
    float bobble_out;
    float bobble_up;
} curve_t;

void hat_style_default(hat_style_t *out)
{
    out->size   = HAT_SIZE_STANDARD;
    out->fold   = HAT_FOLD_STANDARD;
    out->flop   = HAT_FLOP_STANDARD;
    out->bobble = HAT_BOBBLE_STANDARD;
}

static float held(float value, float least, float most, float standard)
{
    return numeric_is_finite(value) ? numeric_clamp(value, least, most) : standard;
}

void hat_style_clamp(hat_style_t *style)
{
    style->size   = held(style->size, HAT_SIZE_LEAST, HAT_SIZE_MOST, HAT_SIZE_STANDARD);
    style->fold   = held(style->fold, HAT_FOLD_LEAST, HAT_FOLD_MOST, HAT_FOLD_STANDARD);
    style->flop   = held(style->flop, HAT_FLOP_LEAST, HAT_FLOP_MOST, HAT_FLOP_STANDARD);
    style->bobble = held(style->bobble, HAT_BOBBLE_LEAST, HAT_BOBBLE_MOST, HAT_BOBBLE_STANDARD);
}

/* The run past the standard fold that ends its tip TIP_ABOVE_BRIM over the brim's top, in U:
 * HatFlop 0.5 is this run, so the standard style is the hat as it was first played. */
static float standard_run(void)
{
    float end = HAT_FOLD_STANDARD * DEGREES;

    return (TUBE_RISE + FOLD_RADIUS * sinf(end) - TIP_ABOVE_BRIM) / -cosf(end);
}

/* The fold keeps the length of the standard bend, FOLD_RADIUS through 140 degrees, at every
 * angle, so turning it further curls the same tube tighter; at 0 the bend is a straight run up. */
static void lay(curve_t *c, float unit, float rise, float fold, float run, float bobble_hang)
{
    float    arc = FOLD_RADIUS * HAT_FOLD_STANDARD * DEGREES * unit;
    uint32_t i;
    uint32_t tip = HAT_TUBE_RINGS - 1u;

    memset(c, 0, sizeof *c);
    c->up[1]     = rise;
    c->length[1] = rise;
    for (i = 0; i < FOLD_SAMPLES; ++i) {
        float share = (float)(i + 1u) / (float)FOLD_SAMPLES;
        float angle = fold * share;
        uint32_t k = 2u + i;

        c->out[k]    = (fold > 1e-4f) ? arc * (1.0f - cosf(angle)) / fold : 0.0f;
        c->up[k]     = rise + ((fold > 1e-4f) ? arc * sinf(angle) / fold : arc * share);
        c->turn[k]   = angle;
        c->length[k] = rise + arc * share;
    }
    c->turn[tip]   = fold;
    c->out[tip]    = c->out[tip - 1u] + run * sinf(fold);
    c->up[tip]     = c->up[tip - 1u] + run * cosf(fold);
    c->length[tip] = c->length[tip - 1u] + run;
    c->bobble_out  = c->out[tip] + bobble_hang * sinf(fold);
    c->bobble_up   = c->up[tip] + bobble_hang * cosf(fold);
}

/* How far a point `r` round, standing `out` from the head's axis and `up` over the brim's top,
 * has to rise to stay off the head: nothing outside `clear`, else enough to clear `top`, the
 * height of the head's top over the brim's. */
static float rise_needed(float out, float up, float r, float clear, float top)
{
    return (out - r < clear && up - r < top) ? top + r - up : 0.0f;
}

/* The extra rise that keeps the run past the fold, the tip and the bobble off the head. Every
 * point past the rise moves up by the same amount and none moves sideways, so one pass is
 * enough. The standard style needs none. */
static float lift(const curve_t *c, float tip_radius, float bobble_radius, float clear, float top)
{
    uint32_t tip = HAT_TUBE_RINGS - 1u;
    float    most = 0.0f;
    uint32_t j;

    for (j = 0; j <= HANG_SAMPLES; ++j) {
        float share = (float)j / (float)HANG_SAMPLES;
        float out = c->out[tip - 1u] + (c->out[tip] - c->out[tip - 1u]) * share;
        float up = c->up[tip - 1u] + (c->up[tip] - c->up[tip - 1u]) * share;

        most = fmaxf(most, rise_needed(out, up, 0.0f, clear, top));
    }
    most = fmaxf(most, rise_needed(c->out[tip], c->up[tip], tip_radius, clear, top));
    return fmaxf(most, rise_needed(c->bobble_out, c->bobble_up, bobble_radius, clear, top));
}

/* The curve into the head's frame. */
static void place(hat_spine_t *s, const curve_t *c, const float base[3], const float up[3],
                  const float droop[3])
{
    uint32_t i;
    int      k;

    for (i = 0; i < HAT_TUBE_RINGS; ++i) {
        for (k = 0; k < 3; ++k) {
            s->centre[i][k]  = base[k] + c->up[i] * up[k] + c->out[i] * droop[k];
            s->tangent[i][k] = cosf(c->turn[i]) * up[k] + sinf(c->turn[i]) * droop[k];
        }
    }
    for (k = 0; k < 3; ++k) {
        s->bobble[k] = base[k] + c->bobble_up * up[k] + c->bobble_out * droop[k];
    }
}

static void cross3(const float a[3], const float b[3], float out[3])
{
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

/* Up and the droop's direction, both unit length: back, turned toward the character's left. */
static bool fold_axes(const float up_in[3], const float forward[3], float up[3], float droop[3])
{
    float f[3];
    float left[3];
    float turn = (float)DROOP_TURN_DEGREES * DEGREES;
    int   k;

    memcpy(up, up_in, 3 * sizeof(float));
    memcpy(f, forward, sizeof f);
    if (!model_unit(up) || !model_unit(f) ||
        fabsf(up[0] * f[0] + up[1] * f[1] + up[2] * f[2]) > 1e-3f) {
        return false;
    }
    /* Up across forward: with z up and +y forward this is -x, the character's left. */
    cross3(up, f, left);
    for (k = 0; k < 3; ++k) {
        droop[k] = -cosf(turn) * f[k] + sinf(turn) * left[k];
    }
    return model_unit(droop);
}

static bool anchor_usable(const hat_anchor_t *a)
{
    return a->radius > 0.0f && numeric_is_finite(a->radius) && a->height > 0.0f &&
           numeric_is_finite(a->height) && numeric_is_finite(a->centre[0]) &&
           numeric_is_finite(a->centre[1]) && numeric_is_finite(a->centre[2]);
}

bool hat_spine(const hat_anchor_t *anchor, const float up_in[3], const float forward[3],
               const hat_style_t *style_in, hat_spine_t *s)
{
    hat_style_t style = *style_in;
    curve_t     c;
    float       up[3];
    float       droop[3];
    float       base[3];
    float       unit;
    float       sink;
    float       top;
    float       raise;
    uint32_t    i;
    int         k;

    hat_style_clamp(&style);
    if (!anchor_usable(anchor) || !fold_axes(up_in, forward, up, droop)) {
        return false;
    }
    unit = anchor->radius * style.size;
    sink = fminf(SINK_SHARE * anchor->height, SINK_MOST * anchor->radius);
    top = (1.0f - BRIM_SHARE) * sink;
    s->brim_radius   = fmaxf(unit, anchor->radius);
    s->brim_depth    = BRIM_SHARE * sink * style.size;
    s->unit          = unit;
    s->bobble_radius = style.bobble * unit;
    lay(&c, unit, TUBE_RISE * unit, style.fold * DEGREES,
        style.flop / HAT_FLOP_STANDARD * standard_run() * unit, BOBBLE_HANG * unit);
    raise = lift(&c, TIP_TAPER * unit, s->bobble_radius,
                 (1.0f + HAT_HEAD_CLEARANCE) * anchor->radius, top);
    if (raise > 0.0f) {
        raise += LIFT_SPARE * unit;
        lay(&c, unit, TUBE_RISE * unit + raise, style.fold * DEGREES,
            style.flop / HAT_FLOP_STANDARD * standard_run() * unit, BOBBLE_HANG * unit);
    }
    for (k = 0; k < 3; ++k) {
        base[k] = anchor->centre[k] - top * up[k];
    }
    place(s, &c, base, up, droop);
    s->length = c.length[HAT_TUBE_RINGS - 1u];
    for (i = 0; i < HAT_TUBE_RINGS; ++i) {
        s->radius[i] = s->brim_radius +
                       (TIP_TAPER * unit - s->brim_radius) * c.length[i] / s->length;
    }
    cross3(up, droop, s->across);
    return model_unit(s->across);
}
