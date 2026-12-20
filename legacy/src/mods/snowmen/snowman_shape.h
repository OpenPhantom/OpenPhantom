/* snowman_shape.h: a snowman as triangles, with no engine in it.
 *
 * He stands on z = 0 with his face to +x, 0.8 units tall, about the size of the player. There is a
 * second one with fewer triangles and no buttons or twigs for further away.
 */
#ifndef SNOWMEN_SNOWMAN_SHAPE_H
#define SNOWMEN_SNOWMAN_SHAPE_H

#include "common/solid_shape.h"

#include <stdbool.h>
#include <stdint.h>

#define SNOWMAN_SNOW   0u
#define SNOWMAN_COAL   1u
#define SNOWMAN_CARROT 2u
#define SNOWMAN_WOOD   3u
#define SNOWMAN_SCARF  4u
#define SNOWMAN_PAINTS 5u

#define SNOWMAN_VERTICES_MOST 5400u

/* Answers how many vertices; `out` has room for SNOWMAN_VERTICES_MOST. `whole` is false when they
 * did not all fit. */
uint32_t snowman_shape_build(bool near, solid_vertex_t *out, bool *whole);

#endif /* SNOWMEN_SNOWMAN_SHAPE_H */
