/* sky_cube.h: the sky as six faces, turned by the camera and projected by the engine.
 *
 * A cube around the eye, each face cut into a grid of quads, built once as directions in the
 * world's own frame. It is at no distance, so only the direction of each corner matters: walking
 * moves nothing and turning moves everything.
 *
 * A cube rather than a dome or a wrapped panorama, and the reason is the camera. A wrapped
 * picture has nothing straight up, an equirectangular one pinches to a point there, and both
 * spend most of their pixels near the horizon. A cube has no special direction: the same
 * sharpness overhead as ahead, and no pole to come apart when the camera is pointed at it. Every
 * quad also belongs to exactly one face, so its texture coordinates are its own place on that
 * face and nothing has to be unwrapped.
 *
 * The faces are named for where they face in the world: north is the engine's own forward, east
 * is to its right, up is up. The bottom face is built like the rest, so a camera that looks
 * straight down finds sky rather than the cleared background; in ordinary play the level's own
 * floor is drawn over it.
 *
 * Two pieces are where a sky goes wrong, and both have tests:
 *
 *   The near plane. A quad with one corner behind the eye cannot be projected corner by corner,
 *   and dropping such a quad leaves a hole at the edge of the picture. Each quad is cut against
 *   the plane in front of the eye first, and a corner made by the cut carries its share of the
 *   colour and of the texture coordinates.
 *
 *   Which way each face points. A face built backwards shows its picture mirrored and nothing
 *   else in the module says so, so each face's direction and each face's own up are checked
 *   against the faces beside them.
 *
 * A face the level did not paint is not drawn. There is no colour to fall back to, because a
 * colour nobody authored is a guess at what the author wanted, and the engine's own background is
 * the honest answer.
 *
 * Internal to editor_b3d_compatibility.
 */
#ifndef EDITOR_B3D_COMPATIBILITY_SKY_CUBE_H
#define EDITOR_B3D_COMPATIBILITY_SKY_CUBE_H

#include "sky_camera.h"

#include <stdbool.h>
#include <stdint.h>

/* The faces, in the order their pictures are named and loaded. */
typedef enum sky_face {
    SKY_FACE_NORTH = 0,
    SKY_FACE_EAST,
    SKY_FACE_SOUTH,
    SKY_FACE_WEST,
    SKY_FACE_UP,
    SKY_FACE_DOWN,
    SKY_FACE_COUNT
} sky_face_t;

/* One corner on its way through the pass: a direction in whichever frame it has reached, and
 * where it sits on its own face. */
typedef struct sky_corner {
    float at[3];
    float u;
    float v;
} sky_corner_t;

#define SKY_CUBE_CLIPPED_MAX 8u

typedef struct sky_cube_settings {
    uint32_t grid;       /* quads along each edge of a face, 1 to 16 */
} sky_cube_settings_t;

/* What a face is drawn with. A face with no texture is drawn in the colour walk alone. */
typedef void *sky_cube_texture_t;

/* Builds the corners. A grid size out of range is brought into it. */
void sky_cube_build(const sky_cube_settings_t *settings);

/* Hands the pass the texture for one face, or NULL to take it away again. `side` is how many
 * texels the picture is across, and the seam inset is worked out from it; 0 with no texture. */
void sky_cube_set_texture(sky_face_t face, sky_cube_texture_t texture, uint32_t side);

/* Where a corner of a face actually samples. A face is its own picture, and the filtering at a
 * texel's own edge reaches past it: at the edge of a face that is off the picture altogether,
 * and what comes back is the far side of it or whatever the device decides, drawn as a hairline
 * down the sky where two faces meet (played 2026-09-22, Coruscant). So the corners are pulled in
 * by half a texel, which is where the outermost texel's own middle is. Split out to be checked
 * on its own. */
float sky_cube_inset_uv(float uv, uint32_t side);

/* One pass, drawn where it is called. Answers how many quads reached the screen. */
uint32_t sky_cube_draw(const sky_view_t *view);

/* Cuts `in` against the plane a little in front of the eye, writing at most
 * SKY_CUBE_CLIPPED_MAX corners into `out` and answering how many. Nothing in view answers 0. */
uint32_t sky_cube_clip_near(const sky_corner_t *in, uint32_t count, sky_corner_t *out);

/* The direction of a point on a face, `u` and `v` both 0 to 1. Split out because a face that
 * faces the wrong way, or a picture that comes out mirrored, is a mistake in this one function
 * and nowhere else. */
void sky_cube_direction(sky_face_t face, float u, float v, float *out);

#endif /* EDITOR_B3D_COMPATIBILITY_SKY_CUBE_H */
