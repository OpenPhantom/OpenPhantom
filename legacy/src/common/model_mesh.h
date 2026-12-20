/* model_mesh.h: the engine's mesh draw, for a DLL that draws something of its own in a mesh's
 * place.
 *
 * rdMesh_draw (0x0040F1E0) is given every mesh of every model with the matrix of its node, model to
 * world. Its two callers are the model draw (0x004100E5) and shot_drawAll (0x00456E17), and both
 * name the model first, through rdMesh_setCurrentThing. A DLL detours the routine, knows a mesh by
 * the start of its record, which is its name, and asks here whose it is.
 *
 * The locations are found by pattern once per DLL; nothing here writes.
 */
#ifndef COMMON_MODEL_MESH_H
#define COMMON_MODEL_MESH_H

#include "common/model_records.h"

#include <stdbool.h>
#include <stdint.h>

typedef void (__cdecl *model_mesh_draw_fn_t)(const void *mesh, const float *matrix);

/* rdMesh_draw's first instruction, `sub esp,0x134`, the bytes a detour takes. */
#define MODEL_MESH_DRAW_PROLOGUE 6u

/* Resolves both patterns once and logs one line a site. False, with the reason logged, when
 * either did not resolve; nothing may then be installed. */
bool model_mesh_resolve(void);

/* rdMesh_draw, or 0 before a successful resolve. */
uintptr_t model_mesh_draw(void);

/* The model the mesh being drawn belongs to, `thing` its record and `model` its 3DO, the name
 * closed with a zero. `key` is the thing's address, or NULL. False when it is no model, is fading
 * away under half, or is coming apart: its own mesh, which fades with it, should then be drawn. */
bool model_mesh_holder(rd_thing_t *thing, rd_model_t *model, uint32_t *key);

#endif /* COMMON_MODEL_MESH_H */
