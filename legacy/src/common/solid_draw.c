/* solid_draw.c: see solid_draw.h. */
#include "common/solid_draw.h"

#include "common/model_frame.h"
#include "common/model_view.h"

#include <math.h>
#include <stddef.h>

#define FULL 255.0f

bool solid_draw_begin(solid_eye_t *eye)
{
    eye->nearest = 0.0f;
    if (!world_draw_ready() || !model_view_read(&eye->view, &eye->nearest, NULL)) {
        return false;
    }
    eye->world = world_draw_world_state();
    return (eye->world & WORLD_STATE_Z_TEST) != 0u;
}

/* The paint's own colour, whiter the more the surface faces the eye when the shape glows. */
static void paint_of(const solid_look_t *look, uint32_t paint, float facing, float out[3])
{
    const float *row = look->palette[(paint < look->paints) ? paint : 0u];
    float        toward = fabsf(facing);
    float        white = look->core * toward * toward;
    int          k;

    for (k = 0; k < 3; ++k) {
        out[k] = row[k] + (FULL - row[k]) * white;
    }
}

/* Colour and place of one corner. False when it is nearer to the eye than may be drawn. */
static bool project(const solid_eye_t *eye, const float to_camera[12],
                    const solid_vertex_t *from, const solid_look_t *look, world_tl_vertex_t *out)
{
    float p[3];
    float n[3];
    float base[3];
    float distance;
    float facing = 0.0f;

    model_transform(to_camera, from->position, p);
    if (!(p[1] >= eye->nearest) || !world_project(&eye->view, p, out)) {
        return false;
    }
    distance = sqrtf(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
    if (model_turn(to_camera, from->normal, n) && distance > 0.0f) {
        facing = -(n[0] * p[0] + n[1] * p[1] + n[2] * p[2]) / distance;
    }
    paint_of(look, from->paint, facing, base);
    out->diffuse  = world_draw_colour(0xFF000000u |
                                      model_shade(base, look->light, facing, 1.0f));
    out->specular = world_fog_specular(&eye->view, p[1]);
    out->tu       = 0.0f;
    out->tv       = 0.0f;
    return true;
}

uint32_t solid_draw_place(const solid_eye_t *eye, const float matrix[12],
                          const solid_vertex_t *from, uint32_t count, const solid_look_t *look,
                          world_tl_vertex_t *out)
{
    float    to_camera[12];
    uint32_t kept = 0;
    uint32_t i;

    model_compose(eye->view.m, matrix, to_camera);
    for (i = 0; i + 2u < count; i += 3u) {
        if (project(eye, to_camera, &from[i], look, &out[kept]) &&
            project(eye, to_camera, &from[i + 1u], look, &out[kept + 1u]) &&
            project(eye, to_camera, &from[i + 2u], look, &out[kept + 2u])) {
            kept += 3u;
        }
    }
    return kept;
}

/* Opaque, depth tested and written, the world's fog, no texture: MODULATE with nothing bound draws
 * the diffuse colour. */
bool solid_draw_submit(const solid_eye_t *eye, const world_tl_vertex_t *vertices, uint32_t count)
{
    uint32_t state = WORLD_STATE_ALWAYS | WORLD_STATE_Z_TEST | WORLD_STATE_Z_WRITE |
                     (eye->world & WORLD_STATE_FOG);
    void    *texture;
    uint32_t before;
    bool     drawn;

    if (count == 0u) {
        return true;
    }
    texture = world_draw_unbind();
    before  = world_draw_apply_state(state);
    drawn   = world_draw_triangles(vertices, count, WORLD_DRAW_CLIPPED);
    (void)world_draw_apply_state(before);
    world_draw_rebind(texture);
    return drawn;
}
