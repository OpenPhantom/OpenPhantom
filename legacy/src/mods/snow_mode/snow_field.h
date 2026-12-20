/* snow_field.h: the arithmetic of snow mode, with no engine in it.
 *
 * The flakes live in a box that travels with the eye: every axis wraps with a positive modulo, so
 * a flake that falls out of the bottom comes back in at the top, one that the eye walks away from
 * comes back in on the far side, and the density stays the same whatever the camera does. Nothing
 * accumulates and nothing is spawned.
 *
 * The projection, the transform into the camera and the vertex fog word are the engine's own,
 * written out in common/world_project.h.
 */
#ifndef SNOW_MODE_SNOW_FIELD_H
#define SNOW_MODE_SNOW_FIELD_H

#include "common/world_draw.h"
#include "common/world_project.h"

#include <stdbool.h>
#include <stdint.h>

#define SNOW_FIELD_MAX_FLAKES 2000u

/* The box around the eye, in world units. The player's body stands a little under one unit tall,
 * so this is about ten body heights across and seven high, three of them below the eye. */
#define SNOW_BOX_HALF_WIDTH   5.0f
#define SNOW_BOX_BELOW        3.0f
#define SNOW_BOX_ABOVE        4.0f

typedef struct snow_flake {
    float x;
    float y;
    float z;              /* world z is up */
    float fall;           /* units a second */
    float phase;          /* radians, where the drift circle stands */
    float turn;           /* radians a second the drift circle turns */
    float radius;         /* world units */
} snow_flake_t;

typedef struct snow_field {
    snow_flake_t flakes[SNOW_FIELD_MAX_FLAKES];
    uint32_t     count;
    uint32_t     random;  /* the generator's state */
} snow_field_t;

/* `value` brought into [low, low + size) by a whole number of `size` steps. A negative distance
 * wraps to the top of the range, and anything that is not a finite number lands on `low`. */
float snow_wrap(float value, float low, float size);

/* Fills the field with `count` flakes spread evenly through the box around `eye`, from `seed`.
 * More than SNOW_FIELD_MAX_FLAKES is held to it. */
void snow_field_seed(snow_field_t *field, uint32_t count, const float eye[3], uint32_t seed);

/* Moves every flake `seconds` on and wraps it back into the box around `eye`. A zero step still
 * wraps, so the box keeps up with a camera that moves while the world is paused. */
void snow_field_step(snow_field_t *field, const float eye[3], float seconds);

/* How visible a flake is for where it sits in the box, 0 at the box's edge and 1 a unit inside
 * it, so a wrap happens where nothing can be seen. */
float snow_flake_edge_fade(const snow_flake_t *flake, const float eye[3]);

/* The z of a unit normal 78 degrees from straight up, where a face begins to carry snow, and 66
 * degrees from it, where it carries all of it. The swamp's banks are steep, about 65 degrees, and a
 * bare one between two white floors looks like a hole in the snow. */
#define SNOW_COVER_NONE 0.20f
#define SNOW_COVER_FULL 0.40f

/* How much snow a face carries, 0 to `strength`: none on a face steeper than about 78 degrees
 * from flat, all of it on one within about 66 degrees, a straight ramp between. `up` is the z of
 * the face's unit normal as seen from the eye. */
float snow_floor_cover(float up, float strength);

/* The z of a face's unit normal as seen from the eye: the normal is turned round when the eye is
 * on its back, as it is under a two sided face seen from below. SNOW_FACE_UNUSABLE when the
 * normal is not a usable direction; that value carries no snow. */
float snow_face_up(const float normal[3], const float corner[3], const float eye[3]);
#define SNOW_FACE_UNUSABLE (-2.0f)

/* The diffuse word of snow over a face whose vertex carried `light`: each colour byte a quarter
 * brighter, held at 255, so snow in a dark room stays dark, and `cover` (0 to 1) as the alpha. */
uint32_t snow_floor_tint(uint32_t light, float cover);

/* Builds one flake as two triangles of a diamond, six vertices. Answers 6, or 0 when the flake
 * is not drawn: behind or too near the eye, past `far_cull` when that is above zero, faded out,
 * or not wholly inside the clip rectangle. `alpha` is the flake's opacity before the fades,
 * `max_radius` the largest a flake may be drawn in pixels, `size` a multiplier on the flake's own
 * radius in the world. The colour is written as given. */
uint32_t snow_flake_quad(const world_view_t *view, const snow_flake_t *flake,
                         const float eye[3], float far_cull, float alpha, float max_radius,
                         float size, uint32_t rgb, world_tl_vertex_t out[6]);

/* The nearest a flake is drawn, and the depth at which it is fully visible again. The engine
 * clips at 0.5 (0x005BB5F8); a flake that close would cover the picture. */
#define SNOW_NEAR_CULL 0.6f
#define SNOW_NEAR_FADE 1.0f

#endif /* SNOW_MODE_SNOW_FIELD_H */
