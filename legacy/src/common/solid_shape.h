/* solid_shape.h: the simple bodies a shape of solid_draw.h is put together from, with no engine in
 * it.
 *
 * Each call adds triangles to a list. A list that is full takes no more and says so in `full`, so a
 * buffer counted too small shows in a test as a missing piece and never as a write past its end.
 * `z` is up.
 */
#ifndef COMMON_SOLID_SHAPE_H
#define COMMON_SOLID_SHAPE_H

#include "common/solid_draw.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct solid_list {
    solid_vertex_t *vertex;
    uint32_t        room;
    uint32_t        count;
    bool            full;
} solid_list_t;

#define SOLID_BOX_VERTICES                36u
#define SOLID_BALL_VERTICES(sides, rings) ((sides) * ((rings) - 1u) * 6u)
#define SOLID_TUBE_VERTICES(sides)        ((sides) * 12u)

/* A box from `low` to `high`. */
void solid_box(solid_list_t *list, const float low[3], const float high[3], uint32_t paint);

/* A ball round `middle`, `sides` round it and `rings` from top to bottom, squeezed by `flat` up and
 * down. At least three sides and two rings. */
void solid_ball(solid_list_t *list, const float middle[3], float radius, float flat,
                uint32_t sides, uint32_t rings, uint32_t paint);

/* A round tube from `from` to `to`, closed at both ends. A radius of 0 makes that end a point. */
void solid_tube(solid_list_t *list, const float from[3], const float to[3], float from_radius,
                float to_radius, uint32_t sides, uint32_t paint);

/* Four corners in order round a flat piece, as two triangles that face the way the corners turn. */
void solid_quad(solid_list_t *list, const float corner[4][3], uint32_t paint);

#endif /* COMMON_SOLID_SHAPE_H */
