/* sky_cube.c: see sky_cube.h. */
#include "sky_cube.h"

#include "sky_texture.h"

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define GRID_MIN  1u
#define GRID_MAX 16u

/* In front of the eye, in the units the directions are built in, which are the cube's own half
 * width of one. The engine's projection refuses a depth at or below zero; this is far enough off
 * it that the reciprocal stays sane at the very edge of the picture. */
#define NEAR_DEPTH 0.02f

static struct {
    sky_cube_settings_t settings;
    sky_corner_t        corner[SKY_FACE_COUNT][(GRID_MAX + 1u) * (GRID_MAX + 1u)];
    sky_cube_texture_t  texture[SKY_FACE_COUNT];
    uint32_t            side[SKY_FACE_COUNT];
    bool                built;
} cube;

/* The six faces. `u` runs left to right across the picture and `v` top to bottom, the way a
 * picture is stored, so the corner at (0, 0) is the top left of that face's own image. */
void sky_cube_direction(sky_face_t face, float u, float v, float *out)
{
    float across = u * 2.0f - 1.0f;
    float down = v * 2.0f - 1.0f;

    switch (face) {
    case SKY_FACE_NORTH:                                  /* the engine's own forward */
        out[0] = across;  out[1] = 1.0f;     out[2] = -down;  break;
    case SKY_FACE_EAST:
        out[0] = 1.0f;    out[1] = -across;  out[2] = -down;  break;
    case SKY_FACE_SOUTH:
        out[0] = -across; out[1] = -1.0f;    out[2] = -down;  break;
    case SKY_FACE_WEST:
        out[0] = -1.0f;   out[1] = across;   out[2] = -down;  break;
    case SKY_FACE_UP:                                     /* the top of the picture is north */
        out[0] = across;  out[1] = -down;    out[2] = 1.0f;   break;
    case SKY_FACE_DOWN:
    default:
        out[0] = across;  out[1] = down;     out[2] = -1.0f;  break;
    }
}

void sky_cube_build(const sky_cube_settings_t *settings)
{
    uint32_t grid;
    uint32_t face;
    uint32_t i;
    uint32_t j;

    if (settings == NULL) {
        return;
    }
    cube.settings = *settings;
    if (cube.settings.grid < GRID_MIN) {
        cube.settings.grid = GRID_MIN;
    }
    if (cube.settings.grid > GRID_MAX) {
        cube.settings.grid = GRID_MAX;
    }
    grid = cube.settings.grid;

    for (face = 0; face < (uint32_t)SKY_FACE_COUNT; ++face) {
        for (j = 0; j <= grid; ++j) {
            for (i = 0; i <= grid; ++i) {
                sky_corner_t *corner = &cube.corner[face][j * (GRID_MAX + 1u) + i];

                corner->u = (float)i / (float)grid;
                corner->v = (float)j / (float)grid;
                sky_cube_direction((sky_face_t)face, corner->u, corner->v, corner->at);
            }
        }
    }
    cube.built = true;
}

void sky_cube_set_texture(sky_face_t face, sky_cube_texture_t texture, uint32_t side)
{
    if ((uint32_t)face < (uint32_t)SKY_FACE_COUNT) {
        cube.texture[face] = texture;
        cube.side[face] = side;
    }
}

float sky_cube_inset_uv(float uv, uint32_t side)
{
    float half;

    if (side < 4u) {
        return uv;      /* a picture this small has no edge worth saving */
    }
    half = 0.5f / (float)side;
    return half + uv * (1.0f - 2.0f * half);
}

uint32_t sky_cube_clip_near(const sky_corner_t *in, uint32_t count, sky_corner_t *out)
{
    uint32_t written = 0;
    uint32_t i;

    if (in == NULL || out == NULL || count < 3u) {
        return 0;
    }
    for (i = 0; i < count; ++i) {
        const sky_corner_t *here = &in[i];
        const sky_corner_t *next = &in[(i + 1u) % count];
        bool here_in = here->at[1] >= NEAR_DEPTH;
        bool next_in = next->at[1] >= NEAR_DEPTH;

        if (here_in && written < SKY_CUBE_CLIPPED_MAX) {
            out[written++] = *here;
        }
        if (here_in != next_in && written < SKY_CUBE_CLIPPED_MAX) {
            float    span = next->at[1] - here->at[1];
            float    part = (span != 0.0f) ? (NEAR_DEPTH - here->at[1]) / span : 0.0f;
            uint32_t axis;

            for (axis = 0; axis < 3u; ++axis) {
                out[written].at[axis] = here->at[axis] + (next->at[axis] - here->at[axis]) * part;
            }
            out[written].u = here->u + (next->u - here->u) * part;
            out[written].v = here->v + (next->v - here->v) * part;
            ++written;
        }
    }
    return (written >= 3u) ? written : 0u;
}

/* One quad of one face, turned, cut, projected and handed to the engine. */
static bool draw_quad(const sky_view_t *view, uint32_t face, uint32_t i, uint32_t j)
{
    const uint32_t row = GRID_MAX + 1u;
    const uint32_t index[4] = { j * row + i, j * row + i + 1u, (j + 1u) * row + i + 1u,
                                (j + 1u) * row + i };
    sky_corner_t   quad[4];
    sky_corner_t   cut[SKY_CUBE_CLIPPED_MAX];
    uint32_t       corners;
    uint32_t       c;

    if (cube.texture[face] == NULL) {
        return false;      /* a face the level did not paint is not drawn */
    }
    for (c = 0; c < 4u; ++c) {
        const sky_corner_t *built = &cube.corner[face][index[c]];

        sky_camera_rotate(view, built->at, quad[c].at);
        quad[c].u = sky_cube_inset_uv(built->u, cube.side[face]);
        quad[c].v = sky_cube_inset_uv(built->v, cube.side[face]);
    }
    corners = sky_cube_clip_near(quad, 4u, cut);
    if (corners == 0u) {
        return false;
    }
    return sky_texture_draw(view, cut, corners, cube.texture[face]);
}

uint32_t sky_cube_draw(const sky_view_t *view)
{
    uint32_t drawn = 0;
    uint32_t face;
    uint32_t i;
    uint32_t j;

    if (!cube.built || view == NULL) {
        return 0;
    }
    for (face = 0; face < (uint32_t)SKY_FACE_COUNT; ++face) {
        for (j = 0; j < cube.settings.grid; ++j) {
            for (i = 0; i < cube.settings.grid; ++i) {
                if (draw_quad(view, face, i, j)) {
                    ++drawn;
                }
            }
        }
    }
    return drawn;
}
