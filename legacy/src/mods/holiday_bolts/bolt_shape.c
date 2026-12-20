/* bolt_shape.c: see bolt_shape.h. */
#include "bolt_shape.h"

#include "common/numeric.h"

#include <stdbool.h>

#define LENGTH_LEAST 0.05f
#define LENGTH_MOST  2.0f      /* the longest bolt is 0.51 */

/* A little more than the half of the engine's own width, 0.011 to 0.018. */
#define RADIUS       0.018f

/* How much of the length each end takes to come to its point: the back is the longer one. */
#define NOSE         0.12f
#define TAIL         0.40f

uint32_t bolt_shape_build(const float low[3], const float high[3], solid_vertex_t *out)
{
    solid_list_t list = { .vertex = out, .room = BOLT_VERTICES };
    float        length = high[1] - low[1];
    float        point[4][3];
    int          i;

    if (!numeric_is_finite(length) || length < LENGTH_LEAST || length > LENGTH_MOST) {
        return 0u;
    }
    for (i = 0; i < 4; ++i) {
        point[i][0] = (low[0] + high[0]) * 0.5f;
        point[i][1] = low[1];
        point[i][2] = (low[2] + high[2]) * 0.5f;
    }
    point[1][1] = low[1] + length * TAIL;
    point[2][1] = high[1] - length * NOSE;
    point[3][1] = high[1];
    solid_tube(&list, point[0], point[1], 0.0f, RADIUS, BOLT_SIDES, 0u);
    solid_tube(&list, point[1], point[2], RADIUS, RADIUS, BOLT_SIDES, 0u);
    solid_tube(&list, point[2], point[3], RADIUS, 0.0f, BOLT_SIDES, 0u);
    return list.count;
}
