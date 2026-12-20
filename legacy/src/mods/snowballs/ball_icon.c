/* ball_icon.c: see ball_icon.h. */
#include "ball_icon.h"

#include "common/numeric.h"

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define TWO_PI 6.2831853f

/* The share of the rectangle's smaller side the ball takes. */
#define FILL   0.94f

/* A ball pressed by hand: how much of its reach the outline loses at most, and how much lighter or
 * darker than its neighbours a point can be. */
#define DENT   0.05f
#define PATCH  0.22f

/* How far out each ring stands. */
static const float RING[BALL_ICON_RINGS] = { 0.34f, 0.62f, 0.82f, 0.91f, 1.0f };

/* How much of PATCH the middle and each ring take. Near the middle the points are so close together
 * that patches would show as a star. */
static const float ROUGH[BALL_ICON_RINGS + 1u] = { 0.0f, 0.0f, 0.6f, 1.0f, 1.0f, 1.0f };

/* The light comes from above and to the left. The lower right half stays a blue grey, because
 * the ammunition count is written over it in yellow. */
static const float LIGHT[3] = { -0.52f, -0.62f, 0.59f };
static const float SHADE[3] = { 132.0f, 150.0f, 186.0f };
static const float SNOW[3] = { 252.0f, 253.0f, 255.0f };
static const float EDGE[3] = { 58.0f, 70.0f, 96.0f };

/* A number from 0 to 1 that is always the same for one place. */
static float uneven(uint32_t ring, uint32_t segment)
{
    uint32_t x = (ring * 73u + segment * 151u + 17u) * 2654435761u;

    return (float)((x >> 16) & 0xFFu) / 255.0f;
}

static uint32_t colour(float x, float y, float patch, bool edge)
{
    float    z = sqrtf(fmaxf(1.0f - x * x - y * y, 0.0f));
    float    lit = x * LIGHT[0] + y * LIGHT[1] + z * LIGHT[2];
    uint32_t rgb = 0;
    int      k;

    lit = numeric_clamp((lit - 0.10f) / 0.75f + patch, 0.0f, 1.0f);
    for (k = 0; k < 3; ++k) {
        float c = edge ? EDGE[k] : SHADE[k] + (SNOW[k] - SHADE[k]) * lit;

        rgb = (rgb << 8) | (uint32_t)(c + 0.5f);
    }
    return rgb;
}

typedef struct disc {
    world_tl_vertex_t base;       /* depth, fog word and alpha */
    float             x;
    float             y;
    float             radius;
} disc_t;

/* The point on ring `ring` at segment `segment`; ring 0 is the middle. */
static world_tl_vertex_t point(const disc_t *disc, uint32_t ring, uint32_t segment)
{
    world_tl_vertex_t v = disc->base;
    uint32_t          place = segment % BALL_ICON_SEGMENTS;
    float             out = (ring == 0u) ? 0.0f : RING[ring - 1u];
    float             around = TWO_PI * (float)place / (float)BALL_ICON_SEGMENTS;
    float             patch = PATCH * ROUGH[ring] * (uneven(ring, place) - 0.5f);
    float             reach = disc->radius * (1.0f - DENT * uneven(0u, place / 2u));
    float             x = out * cosf(around);
    float             y = out * sinf(around);

    v.sx       = disc->x + reach * x;
    v.sy       = disc->y + reach * y;
    v.diffuse |= colour(x, y, patch, ring == BALL_ICON_RINGS);
    return v;
}

uint32_t ball_icon_build(const world_tl_vertex_t *corner, const world_tl_vertex_t *opposite,
                         world_tl_vertex_t *out)
{
    float    width = fabsf(opposite->sx - corner->sx);
    float    height = fabsf(opposite->sy - corner->sy);
    disc_t   disc;
    uint32_t count = 0;
    uint32_t ring;
    uint32_t s;

    disc.base          = *corner;
    disc.base.diffuse &= 0xFF000000u;
    disc.base.tu       = 0.0f;
    disc.base.tv       = 0.0f;
    disc.x             = (corner->sx + opposite->sx) * 0.5f;
    disc.y             = (corner->sy + opposite->sy) * 0.5f;
    disc.radius        = fminf(width, height) * 0.5f * FILL;
    if (!(disc.radius > 0.5f) || !numeric_is_finite(disc.x) || !numeric_is_finite(disc.y) ||
        !numeric_is_finite(disc.radius)) {
        return 0u;
    }
    for (s = 0; s < BALL_ICON_SEGMENTS; ++s) {
        out[count++] = point(&disc, 0u, s);
        out[count++] = point(&disc, 1u, s);
        out[count++] = point(&disc, 1u, s + 1u);
        for (ring = 1u; ring < BALL_ICON_RINGS; ++ring) {
            out[count++] = point(&disc, ring, s);
            out[count++] = point(&disc, ring + 1u, s);
            out[count++] = point(&disc, ring + 1u, s + 1u);
            out[count++] = point(&disc, ring, s);
            out[count++] = point(&disc, ring + 1u, s + 1u);
            out[count++] = point(&disc, ring, s + 1u);
        }
    }
    return count;
}
