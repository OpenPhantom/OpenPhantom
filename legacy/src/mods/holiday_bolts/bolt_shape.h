/* bolt_shape.h: a round streak, pointed at both ends, as triangles, with no engine in it. */
#ifndef HOLIDAY_BOLTS_BOLT_SHAPE_H
#define HOLIDAY_BOLTS_BOLT_SHAPE_H

#include "common/solid_shape.h"

#include <stdint.h>

#define BOLT_SIDES    8u
#define BOLT_VERTICES (3u * SOLID_TUBE_VERTICES(BOLT_SIDES))

/* A streak along y from `low` to `high`, the ends of the engine's flat one, in paint 0. Answers how
 * many vertices; `out` has room for BOLT_VERTICES. 0 for ends that are no streak. */
uint32_t bolt_shape_build(const float low[3], const float high[3], solid_vertex_t *out);

#endif /* HOLIDAY_BOLTS_BOLT_SHAPE_H */
