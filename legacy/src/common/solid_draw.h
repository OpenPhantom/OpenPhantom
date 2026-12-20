/* solid_draw.h: an opaque shape of plain colours, built in code and drawn where the engine stands.
 *
 * A shape is a list of triangles whose corners carry a place, the direction they face and the
 * number of a paint. Drawing one is three steps: the frame's camera, the corners coloured and put
 * on the screen, and the triangles given to the device, depth tested and written and fogged as the
 * world is.
 */
#ifndef COMMON_SOLID_DRAW_H
#define COMMON_SOLID_DRAW_H

#include "common/world_draw.h"
#include "common/world_project.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct solid_vertex {
    float    position[3];
    float    normal[3];
    uint32_t paint;                /* a row of the palette */
} solid_vertex_t;

/* How a shape is coloured. */
typedef struct solid_look {
    const float (*palette)[3];     /* 0 to 255 a channel */
    uint32_t      paints;          /* rows in it; a corner that names none past it takes row 0 */
    float         light[3];        /* 0 to 1 a channel */
    float         core;            /* 0 to 1, how white it glows where it faces the eye */
} solid_look_t;

/* The camera and the world's render state of the frame being drawn. */
typedef struct solid_eye {
    world_view_t view;
    float        nearest;
    uint32_t     world;
} solid_eye_t;

/* Reads both. False when nothing can be drawn: no scene, no camera, or a world drawn without a
 * depth test, where a shape would show through every wall. Needs world_draw_resolve and
 * model_view_resolve. */
bool solid_draw_begin(solid_eye_t *eye);

/* Puts the `count` corners through `matrix`, shape to world, and the camera into `out`, which has
 * room for as many, and answers how many it wrote. A triangle with a corner nearer than
 * eye->nearest is left out whole. */
uint32_t solid_draw_place(const solid_eye_t *eye, const float matrix[12],
                          const solid_vertex_t *from, uint32_t count, const solid_look_t *look,
                          world_tl_vertex_t *out);

/* Hands the triangles to the device. False when it refused them; world_draw_error has the code. */
bool solid_draw_submit(const solid_eye_t *eye, const world_tl_vertex_t *vertices,
                       uint32_t count);

#endif /* COMMON_SOLID_DRAW_H */
