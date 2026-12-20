/* hat_spine.h: the curve the Santa hat's tube follows, and the four numbers a player tunes it
 * with, with no engine in it.
 *
 * The tube rises off the brim, folds over in the plane of the head's up axis and the droop
 * direction, and runs straight on along the fold's last direction to its tip. The hat's size, the
 * fold's angle, how far the tip hangs on and the bobble's size are [santa_hats] keys
 * (santa_hats.c reads them); the ranges and defaults below are also written in the developer
 * menu's hats_tuning_row.h, since two DLLs cannot share a header, and the two are kept in step by
 * hand.
 */
#ifndef SANTA_HATS_HAT_SPINE_H
#define SANTA_HATS_HAT_SPINE_H

#include "hat_shape.h"

#include <stdbool.h>
#include <stdint.h>

/* The tube's rings along the curve: the brim's top, the end of the rise, five through the fold,
 * and the tip. The fold ends at ring 6. */
#define HAT_TUBE_RINGS    8u
#define HAT_FOLD_END_RING 6u

/* How far beyond the hat's fitted radius R from the head's axis anything hanging below the head's
 * top has to stay, as a share of R, so the droop never sinks into the head or the face. */
#define HAT_HEAD_CLEARANCE 0.1f

/* [santa_hats] HatSize: the whole hat times this, about the point it sits on. Below 1 the brim
 * and the tube's base keep the fitted radius R, so the brim still goes round the head. */
#define HAT_SIZE_LEAST      0.5f
#define HAT_SIZE_MOST       2.0f
#define HAT_SIZE_STANDARD   1.0f

/* [santa_hats] HatFold: the degrees the tube turns. 0 is an upright cone, 180 hangs straight
 * down. */
#define HAT_FOLD_LEAST      0.0f
#define HAT_FOLD_MOST       180.0f
#define HAT_FOLD_STANDARD   140.0f

/* [santa_hats] HatFlop: how far the tube runs on past the fold, 0 none and 1 twice the standard.
 * 0.5 is the run that brings the tip of the standard fold to 0.4 R over the brim. */
#define HAT_FLOP_LEAST      0.0f
#define HAT_FLOP_MOST       1.0f
#define HAT_FLOP_STANDARD   0.5f

/* [santa_hats] BobbleSize: the bobble's radius, in units of R. */
#define HAT_BOBBLE_LEAST    0.1f
#define HAT_BOBBLE_MOST     0.6f
#define HAT_BOBBLE_STANDARD 0.28f

typedef struct hat_style {
    float size;
    float fold;     /* degrees */
    float flop;
    float bobble;
} hat_style_t;

/* The four standards. */
void hat_style_default(hat_style_t *out);

/* Each number held to its range; one that is not finite becomes its standard. */
void hat_style_clamp(hat_style_t *style);

/* The curve the tube follows, in the head's frame. */
typedef struct hat_spine {
    float centre[HAT_TUBE_RINGS][3];   /* ring 0 sits on the brim's top, the last is the tip */
    float tangent[HAT_TUBE_RINGS][3];  /* the curve's direction at each ring */
    float radius[HAT_TUBE_RINGS];      /* the tube's radius, never growing toward the tip */
    float length;                      /* along the curve, the brim to the tip */
    float across[3];                   /* square to the plane the tube bends in */
    float bobble[3];                   /* the bobble's centre, just past the tip */
    float bobble_radius;
    float brim_depth;                  /* the brim's height, its foot to its top */
    float brim_radius;                 /* the brim's inner edge and the tube's base */
    float unit;                        /* R times the size, the unit every other length is in */
} hat_spine_t;

/* The tube's curve for a hat on this anchor in this style, clamped first. False when the anchor
 * or the axes cannot carry one: a radius or height that is not a positive finite number, a
 * centre that is not finite, or an up and a forward that are not two square directions. */
bool hat_spine(const hat_anchor_t *anchor, const float up[3], const float forward[3],
               const hat_style_t *style, hat_spine_t *out);

#endif /* SANTA_HATS_HAT_SPINE_H */
