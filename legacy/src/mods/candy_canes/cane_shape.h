/* cane_shape.h: a candy cane along a lightsaber's blade, as triangles, with no engine in it.
 *
 * A round stick with two colours winding round it, straight or with the hook of a candy cane at its
 * end. Each stripe is made of triangles of its own, so that its edge is sharp. It grows with the
 * blade: whatever the four corners say is how long it is.
 */
#ifndef CANDY_CANES_CANE_SHAPE_H
#define CANDY_CANES_CANE_SHAPE_H

#include "common/solid_draw.h"

#include <stdbool.h>
#include <stdint.h>

#define CANE_STRIPES_LEAST 4u
#define CANE_STRIPES_MOST  14u

#define CANE_SIDES         10u
#define CANE_STEPS         3u     /* lengths a stripe is cut into, so it can bend */

/* Two colours a stripe and one turn of the winding left over at the ends, two triangles a piece,
 * and the round face at the tip. */
#define CANE_VERTICES_MOST \
    ((CANE_STRIPES_MOST * 2u + 2u) * CANE_STEPS * CANE_SIDES * 6u + CANE_SIDES * 3u)

/* The paints: a stripe, and the white between two. */
#define CANE_PAINT_WHITE  0u
#define CANE_PAINT_STRIPE 1u

typedef struct cane_style {
    float    radius;
    uint32_t stripes;
    bool     hooked;
} cane_style_t;

/* `corner` is the blade's flat strip as the engine keeps it: two corners at the hilt, then the two
 * at the tip over them. Writes the cane around the middle of the strip, in the same frame, and
 * answers how many vertices; `out` has room for CANE_VERTICES_MOST. The highest point of a hooked
 * cane is where the strip ends. 0 for a blade that is switched off or is no blade. */
uint32_t cane_shape_build(const float corner[4][3], const cane_style_t *style,
                          solid_vertex_t *out);

#endif /* CANDY_CANES_CANE_SHAPE_H */
