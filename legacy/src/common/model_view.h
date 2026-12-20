/* model_view.h: the camera and projection the engine draws its models with, and fx_thingDraw.
 *
 * fx_thingDraw (0x00438E78) runs once for every object bapobj_drawAll draws, straight after the
 * model draw. A DLL that draws something of its own on a model detours it: once the original has
 * returned, the thing's node matrices are the ones it was just drawn with. The cells here carry a
 * mesh through the same camera and projection as the model's own vertices.
 *
 * Every location is found by pattern once per DLL; nothing here writes.
 */
#ifndef COMMON_MODEL_VIEW_H
#define COMMON_MODEL_VIEW_H

#include "common/world_project.h"

#include <stdbool.h>
#include <stdint.h>

/* fx_thingDraw's first three instructions, `push ebp / mov ebp,esp / cmp [ebp+0x14],0`, the bytes
 * a detour takes. */
#define MODEL_THING_DRAW_PROLOGUE 7u

/* `mode` is 0 from bapobj_drawAll and 1 from bapobj_drawMirrored, a reflection. `drawn` is what
 * bapthing_dispatch answered, 0 when the thing was culled and nothing was drawn. */
typedef void (__cdecl *model_thing_draw_fn_t)(void *obj, const float *pose, int32_t mode,
                                              int32_t drawn);

/* Resolves the patterns and world_project's once and logs one line a site. False, with the
 * reason logged, when any location did not resolve; nothing may then be installed. */
bool model_view_resolve(void);

/* fx_thingDraw, or 0 before a successful resolve. */
uintptr_t model_view_thing_draw(void);

/* The camera and projection the models of this frame are drawn with, the fog from the world's.
 * `nearest` is the nearest depth a triangle may be drawn at: the world is clipped at 0.5
 * (0x005BB5F8), and a z inside 0 to 1 needs a depth of at least the depth scale. `world_z_scale`
 * is the world's own depth scale, for a log line. Either may be NULL. False when there is no
 * camera. */
bool model_view_read(world_view_t *view, float *nearest, float *world_z_scale);

#endif /* COMMON_MODEL_VIEW_H */
