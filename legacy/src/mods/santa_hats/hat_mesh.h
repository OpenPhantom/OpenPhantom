/* hat_mesh.h: the Santa hat's mesh, built in the head's frame from its anchor (hat_shape.h) and
 * the curve of its tube (hat_spine.h), with no engine in it. It is built again for every model
 * when a player changes the style.
 *
 * A brim, then a red tube that rises from it, folds over above the head and hangs out behind it
 * and a little to one side, tapering as it goes, and a white bobble hanging at its end. The fold
 * is a curve in the plane of the head's up axis and the droop direction, sampled by rings square
 * to the curve, so the bend reads smoothly from the game's high camera.
 */
#ifndef SANTA_HATS_HAT_MESH_H
#define SANTA_HATS_HAT_MESH_H

#include "hat_shape.h"
#include "hat_spine.h"

#include <stdbool.h>
#include <stdint.h>

/* Around the brim and the tube, and around the bobble. */
#define HAT_SEGMENTS        8u
#define HAT_BOBBLE_SEGMENTS 6u

/* Brim: outer wall, top ring and underside, two rings of HAT_SEGMENTS each. Tube: its rings and
 * a cap on the tip, since a small bobble no longer covers it. Bobble: two rings and two poles. */
#define HAT_VERTICES  (6u * HAT_SEGMENTS + HAT_TUBE_RINGS * HAT_SEGMENTS + 1u + \
                       2u * HAT_BOBBLE_SEGMENTS + 2u)
#define HAT_TRIANGLES (3u * 2u * HAT_SEGMENTS + (HAT_TUBE_RINGS - 1u) * 2u * HAT_SEGMENTS + \
                       HAT_SEGMENTS + 4u * HAT_BOBBLE_SEGMENTS)
#define HAT_INDICES   (3u * HAT_TRIANGLES)

/* One DrawPrimitive takes at most 0x800 vertices (the engine's cap at 0x00487716), so a whole hat
 * stays one call; and the indices are 16 bits. */
_Static_assert(HAT_TRIANGLES <= 200u, "a hat stays within about 200 triangles");
_Static_assert(HAT_INDICES <= 0x800u, "a hat is one draw call");
_Static_assert(HAT_VERTICES <= 0xFFFFu, "a hat's indices fit 16 bits");

/* One hat, indexed triangles in the head's frame. `white` marks the brim and the bobble; `tone`
 * multiplies a vertex's colour, below 1 on the underside of the fold and above it on top. The
 * brim's 6 * HAT_SEGMENTS vertices come first. */
typedef struct hat_mesh {
    uint32_t vertex_count;
    uint32_t index_count;
    float    position[HAT_VERTICES][3];
    float    normal[HAT_VERTICES][3];
    float    tone[HAT_VERTICES];
    uint8_t  white[HAT_VERTICES];
    uint16_t index[HAT_INDICES];
} hat_mesh_t;

/* Builds the hat in this style, clamped first. False when hat_spine is. */
bool hat_build(const hat_anchor_t *anchor, const float up[3], const float forward[3],
               const hat_style_t *style, hat_mesh_t *out);

#endif /* SANTA_HATS_HAT_MESH_H */
