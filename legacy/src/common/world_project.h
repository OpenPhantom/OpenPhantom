/* world_project.h: the engine's projection and vertex fog, written out from the bytes.
 *
 * The projection is the engine's own, bapvrt_projectVertex at 0x0041AF30, and the transform into
 * the camera is the one bapvrt_submitWorld applies with mat34_transform at 0x0047E34D. Both are
 * written out here so a unit test can hold them to the engine's numbers, and the cells they read
 * are found by pattern once per DLL (world_project_resolve).
 */
#ifndef COMMON_WORLD_PROJECT_H
#define COMMON_WORLD_PROJECT_H

#include "common/world_draw.h"

#include <stdbool.h>
#include <stdint.h>

/* What the engine drew the frame with, copied out of its cells. */
typedef struct world_view {
    float m[12];          /* the camera's transform, as bapvrt_submitWorld receives it */
    float focal;          /* pixels */
    float centre_x;
    float centre_y;
    float z_scale;        /* 0.5, written each frame at 0x004198BE */
    bool  z_greater;      /* the compare cell holds 0x10, D3DCMP_GREATER */
    bool  vertex_fog;     /* the engine writes the fog factor into the specular alpha */
    float fog_near;
    float fog_far;
    float fog_span;
    float fog_peak;
    float clip_left;
    float clip_top;
    float clip_right;
    float clip_bottom;
} world_view_t;

/* The projection's cells, read out of bapvrt_projectVertex. A cell whose pattern did not resolve
 * is NULL; `fog_agrees` is false when the two operands that name the fog's near end, or the two
 * that name its peak, name different cells. */
typedef struct world_projection {
    const volatile float   *focal;
    const volatile float   *centre_x;
    const volatile float   *centre_y;
    const volatile int32_t *vertex_fog;
    const volatile float   *fog_near;
    const volatile float   *fog_far;
    const volatile float   *fog_span;
    const volatile float   *fog_peak;
    const volatile float   *clip_left;
    const volatile float   *clip_right;
    const volatile float   *clip_top;
    const volatile float   *clip_bottom;
    const volatile float   *z_scale;
    volatile uint32_t      *z_compare;   /* the depth compare cell */
    bool                    fog_agrees;
} world_projection_t;

/* Resolves the projection's patterns once and logs one line a site. True when every cell
 * resolved and the fog's operands agree. Install time only; a second call answers the first
 * one's result. */
bool world_project_resolve(void);

/* The cells as resolved, after world_project_resolve, whether or not all of them did. */
const world_projection_t *world_project_cells(void);

/* Fills every field of `view` but `m` from the engine's cells. False, and `view` untouched,
 * unless world_project_resolve answered true. */
bool world_project_read(world_view_t *view);

/* A world point into the camera: out[0] right, out[1] depth, out[2] up. */
void world_to_camera(const float m[12], const float point[3], float out[3]);

/* The eye the transform puts at the camera's origin. False when the transform cannot be inverted
 * or holds a number that is not finite. */
bool world_eye_from_view(const float m[12], float eye[3]);

/* The screen position and depth values of a camera space point, as 0x0041AF30 computes them.
 * False when the point is not in front of the camera. */
bool world_project(const world_view_t *view, const float camera[3], world_tl_vertex_t *out);

/* The specular word the engine gives a vertex at `depth`: 0xFF000000 without vertex fog or at
 * the near end of the band, 0 beyond the far end, and the ramp between. */
uint32_t world_fog_specular(const world_view_t *view, float depth);

#endif /* COMMON_WORLD_PROJECT_H */
