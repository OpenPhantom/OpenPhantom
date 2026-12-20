/* present_shape.h: a wrapped box with a lid, a ribbon both ways round it and a bow on top, as
 * triangles, with no engine in it. `z` is up. */
#ifndef PRESENTS_PRESENT_SHAPE_H
#define PRESENTS_PRESENT_SHAPE_H

#include "common/solid_shape.h"

#include <stdint.h>

#define PRESENT_LOOPS       4u
#define PRESENT_LOOP_PIECES 8u
#define PRESENT_KNOT_SIDES  8u
#define PRESENT_KNOT_RINGS  5u

/* The box, the lid and the two ribbons, the bow's loops and its knot. */
#define PRESENT_VERTICES                                                    \
    (4u * SOLID_BOX_VERTICES + PRESENT_LOOPS * PRESENT_LOOP_PIECES * 6u +   \
     SOLID_BALL_VERTICES(PRESENT_KNOT_SIDES, PRESENT_KNOT_RINGS))

/* Wraps what lies between `low` and `high`: the box is a little larger all round, and no side of
 * it is shorter than the least a present needs to look like one. Its bottom is where the thing's
 * is. Answers how many vertices; `out` has room for PRESENT_VERTICES. 0 for ends that are no
 * numbers or are further apart than any pickup. */
uint32_t present_shape_build(const float low[3], const float high[3], solid_vertex_t *out);

#endif /* PRESENTS_PRESENT_SHAPE_H */
