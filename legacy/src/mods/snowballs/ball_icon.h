/* ball_icon.h: the snowball on the status bar, as triangles, with no engine in it. */
#ifndef SNOWBALLS_BALL_ICON_H
#define SNOWBALLS_BALL_ICON_H

#include "common/world_draw.h"

#include <stdint.h>

#define BALL_ICON_SEGMENTS 24u
#define BALL_ICON_RINGS    5u     /* the last of them the outline */
#define BALL_ICON_VERTICES (BALL_ICON_SEGMENTS * 3u + \
                            (BALL_ICON_RINGS - 1u) * BALL_ICON_SEGMENTS * 6u)

/* A round ball in the middle of the rectangle from `corner` to `opposite`, as large as fits. It
 * takes its alpha, its depth and its fog word from `corner`, the sprite's own first vertex.
 * Writes BALL_ICON_VERTICES and answers that, or 0 for a rectangle with no room in it. */
uint32_t ball_icon_build(const world_tl_vertex_t *corner, const world_tl_vertex_t *opposite,
                         world_tl_vertex_t *out);

#endif /* SNOWBALLS_BALL_ICON_H */
