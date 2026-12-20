/* snow_field.c: see snow_field.h. */
#include "snow_field.h"

#include "common/numeric.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#define TWO_PI            6.28318531f

/* The fall speeds and the drift of real snow, at about two metres to the unit: 0.7 to 1.2 metres
 * a second downwards and a slow circle a quarter of a metre a second wide. */
#define FALL_SLOWEST      0.35f
#define FALL_RANGE        0.25f
#define DRIFT_SPEED       0.12f
#define TURN_SLOWEST      0.6f
#define TURN_RANGE        0.8f
#define RADIUS_SMALLEST   0.008f
#define RADIUS_RANGE      0.008f

/* How far inside the box a flake is fully visible. */
#define EDGE_FADE         1.0f

float snow_wrap(float value, float low, float size)
{
    float offset;

    if (!numeric_is_finite(value) || !numeric_is_finite(low) || !(size > 0.0f) ||
        !numeric_is_finite(size)) {
        return low;
    }
    offset = fmodf(value - low, size);
    if (offset < 0.0f) {
        offset += size;
    }
    /* A distance a hair below zero comes back as exactly `size` after the add: the top of the
     * range, outside it. */
    if (!(offset >= 0.0f) || offset >= size) {
        offset = 0.0f;
    }
    return low + offset;
}

/* A linear congruential generator, the constants of the common 32-bit one. Its low bits are
 * poor, so only the top 24 are used. */
static float next_unit(uint32_t *state)
{
    *state = *state * 1664525u + 1013904223u;
    return (float)(*state >> 8) * (1.0f / 16777216.0f);
}

static bool eye_is_finite(const float eye[3])
{
    return numeric_is_finite(eye[0]) && numeric_is_finite(eye[1]) && numeric_is_finite(eye[2]);
}

void snow_field_seed(snow_field_t *field, uint32_t count, const float eye[3], uint32_t seed)
{
    uint32_t i;

    if (count > SNOW_FIELD_MAX_FLAKES) {
        count = SNOW_FIELD_MAX_FLAKES;
    }
    field->count  = eye_is_finite(eye) ? count : 0u;
    field->random = seed;
    for (i = 0; i < field->count; ++i) {
        snow_flake_t *flake = &field->flakes[i];

        flake->x      = eye[0] - SNOW_BOX_HALF_WIDTH + next_unit(&field->random) *
                        (2.0f * SNOW_BOX_HALF_WIDTH);
        flake->y      = eye[1] - SNOW_BOX_HALF_WIDTH + next_unit(&field->random) *
                        (2.0f * SNOW_BOX_HALF_WIDTH);
        flake->z      = eye[2] - SNOW_BOX_BELOW + next_unit(&field->random) *
                        (SNOW_BOX_BELOW + SNOW_BOX_ABOVE);
        flake->fall   = FALL_SLOWEST + next_unit(&field->random) * FALL_RANGE;
        flake->phase  = next_unit(&field->random) * TWO_PI;
        flake->turn   = TURN_SLOWEST + next_unit(&field->random) * TURN_RANGE;
        flake->radius = RADIUS_SMALLEST + next_unit(&field->random) * RADIUS_RANGE;
    }
}

void snow_field_step(snow_field_t *field, const float eye[3], float seconds)
{
    const float width = 2.0f * SNOW_BOX_HALF_WIDTH;
    const float height = SNOW_BOX_BELOW + SNOW_BOX_ABOVE;
    uint32_t    i;

    if (!eye_is_finite(eye)) {
        return;
    }
    if (!(seconds > 0.0f) || !numeric_is_finite(seconds)) {
        seconds = 0.0f;
    }
    for (i = 0; i < field->count; ++i) {
        snow_flake_t *flake = &field->flakes[i];

        flake->phase = snow_wrap(flake->phase + flake->turn * seconds, 0.0f, TWO_PI);
        flake->x += DRIFT_SPEED * cosf(flake->phase) * seconds;
        flake->y += DRIFT_SPEED * sinf(flake->phase) * seconds;
        flake->z -= flake->fall * seconds;
        flake->x = snow_wrap(flake->x, eye[0] - SNOW_BOX_HALF_WIDTH, width);
        flake->y = snow_wrap(flake->y, eye[1] - SNOW_BOX_HALF_WIDTH, width);
        flake->z = snow_wrap(flake->z, eye[2] - SNOW_BOX_BELOW, height);
    }
}

/* The horizontal fade is round, so turning on the spot never shows the square the box wraps in;
 * the corners of the square hold flakes that are never seen. */
float snow_flake_edge_fade(const snow_flake_t *flake, const float eye[3])
{
    float dx = flake->x - eye[0];
    float dy = flake->y - eye[1];
    float across = sqrtf(dx * dx + dy * dy);
    float below = flake->z - (eye[2] - SNOW_BOX_BELOW);
    float above = (eye[2] + SNOW_BOX_ABOVE) - flake->z;
    float side = numeric_clamp((SNOW_BOX_HALF_WIDTH - across) / EDGE_FADE, 0.0f, 1.0f);
    float level = numeric_clamp(((below < above) ? below : above) / EDGE_FADE, 0.0f, 1.0f);

    return side * level;
}

float snow_floor_cover(float up, float strength)
{
    float cover;

    if (!(up > SNOW_COVER_NONE) || !(strength > 0.0f)) {
        return 0.0f;
    }
    cover = numeric_clamp((up - SNOW_COVER_NONE) / (SNOW_COVER_FULL - SNOW_COVER_NONE), 0.0f, 1.0f);
    return cover * numeric_clamp(strength, 0.0f, 1.0f);
}

/* The engine calls a face front facing when (corner - eye) . normal is below zero, at
 * 0x00419CE8 to 0x00419D1C. */
float snow_face_up(const float normal[3], const float corner[3], const float eye[3])
{
    float length = sqrtf(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
    float side;

    if (!(length > 1e-6f) || !numeric_is_finite(length)) {
        return SNOW_FACE_UNUSABLE;
    }
    side = (corner[0] - eye[0]) * normal[0] + (corner[1] - eye[1]) * normal[1] +
           (corner[2] - eye[2]) * normal[2];
    if (!numeric_is_finite(side)) {
        return SNOW_FACE_UNUSABLE;
    }
    return (side > 0.0f) ? -normal[2] / length : normal[2] / length;
}

static uint32_t brighter(uint32_t channel)
{
    uint32_t raised = channel + channel / 4u;

    return (raised > 255u) ? 255u : raised;
}

uint32_t snow_floor_tint(uint32_t light, float cover)
{
    uint32_t alpha = (uint32_t)numeric_clamp(floorf(cover * 255.0f + 0.5f), 0.0f, 255.0f);

    return (alpha << 24) | (brighter((light >> 16) & 0xFFu) << 16) |
           (brighter((light >> 8) & 0xFFu) << 8) | brighter(light & 0xFFu);
}

static void set_vertex(world_tl_vertex_t *v, const world_tl_vertex_t *centre, float x,
                       float y)
{
    *v    = *centre;
    v->sx = x;
    v->sy = y;
}

uint32_t snow_flake_quad(const world_view_t *view, const snow_flake_t *flake,
                         const float eye[3], float far_cull, float alpha, float max_radius,
                         float size, uint32_t rgb, world_tl_vertex_t out[6])
{
    float             point[3] = { flake->x, flake->y, flake->z };
    float             camera[3];
    float             fade;
    float             radius;
    uint32_t          level;
    world_tl_vertex_t centre;

    world_to_camera(view->m, point, camera);
    if (!(camera[1] >= SNOW_NEAR_CULL) || (far_cull > 0.0f && camera[1] > far_cull)) {
        return 0u;
    }
    fade = snow_flake_edge_fade(flake, eye) *
           numeric_clamp((camera[1] - SNOW_NEAR_CULL) / (SNOW_NEAR_FADE - SNOW_NEAR_CULL),
                         0.0f, 1.0f);
    level = (uint32_t)numeric_clamp(floorf(alpha * fade * 255.0f + 0.5f), 0.0f, 255.0f);
    if (level == 0u || !world_project(view, camera, &centre)) {
        return 0u;
    }
    radius = numeric_clamp(view->focal * flake->radius * size / camera[1], 1.0f, max_radius);
    /* Wholly inside the engine's clip rectangle, the canvas edges bapvrt_frameSetup copies into
     * four cells each frame from 0x00419810, so the quad can be drawn unclipped as the engine
     * draws a face that needs no clipping. A flake at the edge of the picture is left out. */
    if (centre.sx - radius < view->clip_left || centre.sx + radius > view->clip_right ||
        centre.sy - radius < view->clip_top || centre.sy + radius > view->clip_bottom) {
        return 0u;
    }
    centre.diffuse  = (level << 24) | (rgb & 0x00FFFFFFu);
    centre.specular = world_fog_specular(view, camera[1]);
    centre.tu       = 0.0f;
    centre.tv       = 0.0f;
    /* A diamond: top, right, bottom, then top, bottom, left. The device draws both windings, the
     * engine sets D3DRENDERSTATE_CULLMODE to D3DCULL_NONE once at 0x00489D02. */
    set_vertex(&out[0], &centre, centre.sx, centre.sy - radius);
    set_vertex(&out[1], &centre, centre.sx + radius, centre.sy);
    set_vertex(&out[2], &centre, centre.sx, centre.sy + radius);
    set_vertex(&out[3], &centre, centre.sx, centre.sy - radius);
    set_vertex(&out[4], &centre, centre.sx, centre.sy + radius);
    set_vertex(&out[5], &centre, centre.sx - radius, centre.sy);
    return 6u;
}
