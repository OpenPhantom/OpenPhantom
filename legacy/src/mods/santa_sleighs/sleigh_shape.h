/* sleigh_shape.h: a sleigh as triangles, cut to the size of what rides in it, with no engine in it.
 *
 * `y` is forward and `z` is up, as on every model of the game.
 */
#ifndef SANTA_SLEIGHS_SLEIGH_SHAPE_H
#define SANTA_SLEIGHS_SLEIGH_SHAPE_H

#include "common/solid_draw.h"

#include <stdbool.h>
#include <stdint.h>

typedef enum sleigh_paint {
    SLEIGH_RED,
    SLEIGH_LINING,
    SLEIGH_GOLD,
    SLEIGH_GREEN,
    SLEIGH_WHITE,
    SLEIGH_BLUE,
    SLEIGH_SACK,
    SLEIGH_PAINTS
} sleigh_paint_t;

extern const float SLEIGH_PAINT[SLEIGH_PAINTS][3];

typedef enum sleigh_cargo {
    SLEIGH_EMPTY,
    SLEIGH_SACK_ABOARD,        /* a sack on the bench at the back */
    SLEIGH_PRESENTS            /* a heap of presents between load_back and load_front */
} sleigh_cargo_t;

typedef struct sleigh_cut {
    float          middle;     /* the x of its middle */
    float          half;       /* half of its width */
    float          back;
    float          front;
    float          bottom;     /* the z of its floor */
    float          rail;       /* the z of its sides, which rise further at the front and back */
    float          ground;     /* the z of its runners */
    sleigh_cargo_t cargo;
    float          load_back;
    float          load_front;
    float          load_top;
    bool           reins;      /* from `hand`, one each side, to the front */
    float          hand[3];
} sleigh_cut_t;

#define SLEIGH_VERTICES_MOST 6400u

/* Answers how many vertices. `out` has room for SLEIGH_VERTICES_MOST; `whole` is false when it did
 * not fit. */
uint32_t sleigh_shape_build(const sleigh_cut_t *cut, solid_vertex_t *out, bool *whole);

#endif /* SANTA_SLEIGHS_SLEIGH_SHAPE_H */
