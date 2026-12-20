/* hat_shape.h: the Santa hat as numbers, with no engine in it.
 *
 * A hat is measured once per model, in the frame the head mesh's own vertices are stored in,
 * and built from that measure by hat_mesh.h. The
 * head node's matrix carries that frame into the world (rdThing_drawNode at 0x004100A0 hands it to
 * the mesh draw), so the hat follows every animation, cutscene and scale the head does, with one
 * matrix product a frame.
 *
 * Matrices are the engine's mat34: twelve floats, three basis rows and then the translation, and
 * a point goes to x * row0 + y * row1 + z * row2 + t (mat34_transform at 0x0047E34D). The world's
 * z is up and a character faces +y.
 */
#ifndef SANTA_HATS_HAT_SHAPE_H
#define SANTA_HATS_HAT_SHAPE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The engine transforms at most 512 vertices of one mesh (g_meshVertLive at 0x005B8658 holds
 * 512); a head with more is not one this was written against. */
#define HAT_HEAD_MOST_VERTICES 512u

/* Where a hat sits on one head, in the head's frame. */
typedef struct hat_anchor {
    float centre[3];  /* on the hat's axis, at the height of the head's highest vertex */
    float height;     /* the head, lowest vertex to highest, along the up axis */
    float radius;     /* the hat's radius at the brim */
} hat_anchor_t;

/* The node is the head: its name is exactly "head", the comparison the engine makes against its
 * own name table at 0x004AA448. `size` bounds the read; a name with no terminator inside it is
 * not "head". */
bool hat_node_is_head(const char *name, size_t size);

/* Whether a model with a head node wears a hat. False for the models in the skip list, compared
 * by the model's own name (the 3DO name the model record starts with) without regard to case. */
bool hat_model_wears(const char *name, size_t size);

/* The head's up and forward directions in its own frame, from the rest rotations of the chain
 * from the root to the head, root first (`count` matrices, of which only the rotation is read).
 * Up is world z carried back through the chain, forward world +y made square to it. False when
 * the chain is empty, holds a number that is not finite, or gives no usable direction. */
bool hat_axes(const float (*rest)[12], uint32_t count, float up[3], float forward[3]);

/* Where the hat sits, from the head mesh's vertices and the up axis. False for no vertices, a
 * vertex that is not finite, an up that is not a direction, or a head with no height or width. */
bool hat_anchor_from_head(const float (*vertices)[3], uint32_t count, const float up[3],
                          hat_anchor_t *out);

#endif /* SANTA_HATS_HAT_SHAPE_H */
