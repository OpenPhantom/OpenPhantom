/* sky_camera.h: where the camera is looking, and how the engine turns that into pixels.
 *
 * A sky is fixed to the world and not to the picture, so every frame it has to be turned by
 * whatever the camera is doing and then projected the way the engine projects everything else.
 * Both come from the engine itself rather than from arithmetic of our own:
 *
 *   The current camera holds a view matrix at a fixed offset. Its three vectors are the camera's
 *   own axes, and the engine's transform reads them as the columns of the rotation, so a world
 *   direction becomes a camera-space one with nine multiplies and no translation. A direction is
 *   all a sky needs: the sky is at no distance, so where the camera stands does not move it.
 *
 *   The projection is the world's own, three cells the engine refreshes whenever the view is set
 *   up: the focal length in pixels and the centre of the picture. Taking those rather than a
 *   field of view of our own means a changed field of view, a changed resolution or a changed
 *   aspect all reach the sky without this module knowing they happened.
 *
 * The camera-space convention, from the engine's own projection: x to the right, y forward into
 * the picture, z up. A point with y at or below zero is behind the eye and has no projection.
 *
 * Internal to editor_b3d_compatibility.
 */
#ifndef EDITOR_B3D_COMPATIBILITY_SKY_CAMERA_H
#define EDITOR_B3D_COMPATIBILITY_SKY_CAMERA_H

#include <stdbool.h>
#include <stdint.h>

typedef struct sky_view {
    float rotation[9];   /* world to camera, row major: camera x, then y, then z */
    float focal_px;      /* the engine's own projection scale */
    float centre_x;
    float centre_y;
} sky_view_t;

/* Resolves the camera cell and the three projection cells. False when any refuses, with the
 * reason in the log. Writes nothing into the engine. */
bool sky_camera_resolve(void);

/* This frame's view. False before sky_camera_resolve(), when no camera is set up yet, or when
 * the projection has no size, which is every frame before the first level is drawn. */
bool sky_camera_frame(sky_view_t *out);

/* A world direction turned into camera space by `view`. Split out to be checked on its own. */
void sky_camera_rotate(const sky_view_t *view, const float *world, float *camera);

/* The camera-space point `camera` projected to pixels, with the reciprocal of its depth. The
 * caller has already made sure the depth is positive. */
void sky_camera_project(const sky_view_t *view, const float *camera, float *out_x, float *out_y,
                        float *out_rhw);

#endif /* EDITOR_B3D_COMPATIBILITY_SKY_CAMERA_H */
