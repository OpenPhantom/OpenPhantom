/* hat_mesh.c: see hat_mesh.h. Every size comes from the spine (hat_spine.c), so a hat scales
 * with the head it sits on and with HatSize. */
#include "hat_mesh.h"

#include "hat_frame.h"

#include "common/numeric.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define TWO_PI      6.28318531f

static const float ORIGIN[3] = { 0.0f, 0.0f, 0.0f };

/* The brim reaches 10% past the tube's base and tucks 15% under it. */
#define BRIM_REACH         1.10f
#define BRIM_TUCK          0.85f

#define BOBBLE_LATITUDE    0.61086524f   /* 35 degrees, the bobble's two rings */

/* The fold's shading, baked per vertex: a tube surface facing straight down keeps 45% of its
 * colour and one facing straight up gains 15%, so the underside of the fold reads dark and its
 * top light from any camera. */
#define TONE_UNDER         0.45f
#define TONE_LIFT          0.15f

static float dot3(const float a[3], const float b[3])
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static void cross3(const float a[3], const float b[3], float out[3])
{
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

/* out = a * p + b * q + c */
static void blend(float a, const float p[3], float b, const float q[3], const float c[3],
                  float out[3])
{
    int k;

    for (k = 0; k < 3; ++k) {
        out[k] = a * p[k] + b * q[k] + c[k];
    }
}

static void put(hat_mesh_t *m, const float p[3], const float n[3], bool white, float tone)
{
    uint32_t v = m->vertex_count++;

    memcpy(m->position[v], p, sizeof m->position[v]);
    memcpy(m->normal[v], n, sizeof m->normal[v]);
    m->white[v] = white ? 1u : 0u;
    m->tone[v]  = tone;
}

/* A ring of `n` vertices around `centre` in the plane of `e1` and `e2`, normals leaning by `lean`
 * along `axis`. Answers the first vertex. */
static uint32_t ring(hat_mesh_t *m, uint32_t n, const float centre[3], const float e1[3],
                     const float e2[3], const float axis[3], float radius, float lean, bool white)
{
    uint32_t first = m->vertex_count;
    uint32_t i;

    for (i = 0; i < n; ++i) {
        float angle = TWO_PI * (float)i / (float)n;
        float out[3];
        float normal[3];
        float point[3];

        blend(cosf(angle), e1, sinf(angle), e2, ORIGIN, out);
        blend(1.0f, out, lean, axis, ORIGIN, normal);
        (void)model_unit(normal);
        blend(radius, out, 0.0f, axis, centre, point);
        put(m, point, normal, white, 1.0f);
    }
    return first;
}

static void triangle(hat_mesh_t *m, uint32_t a, uint32_t b, uint32_t c)
{
    m->index[m->index_count++] = (uint16_t)a;
    m->index[m->index_count++] = (uint16_t)b;
    m->index[m->index_count++] = (uint16_t)c;
}

/* Two rings of `n` joined by quads. */
static void band(hat_mesh_t *m, uint32_t a, uint32_t b, uint32_t n)
{
    uint32_t i;

    for (i = 0; i < n; ++i) {
        uint32_t j = (i + 1u) % n;

        triangle(m, a + i, a + j, b + j);
        triangle(m, a + i, b + j, b + i);
    }
}

/* A ring of `n` closed on one vertex. */
static void fan(hat_mesh_t *m, uint32_t apex, uint32_t a, uint32_t n)
{
    uint32_t i;

    for (i = 0; i < n; ++i) {
        triangle(m, a + i, a + (i + 1u) % n, apex);
    }
}

/* Every ring is laid out from the same two directions the tube's first ring uses, so the brim's
 * inner edge and the tube's base are one circle of the same eight points. */
static void build_brim(hat_mesh_t *m, const hat_spine_t *s, const float e1[3])
{
    const float *up = s->tangent[0];
    const float  down[3] = { -up[0], -up[1], -up[2] };
    const float *high = s->centre[0];
    float        low[3];
    float        radius = s->brim_radius;
    float        reach = BRIM_REACH * radius;
    uint32_t     wall_low;
    uint32_t     wall_high;
    uint32_t     top_out;
    uint32_t     top_in;
    uint32_t     under_out;
    uint32_t     under_in;
    uint32_t     i;

    blend(-s->brim_depth, up, 0.0f, up, high, low);
    wall_low  = ring(m, HAT_SEGMENTS, low, e1, s->across, up, reach, 0.0f, true);
    wall_high = ring(m, HAT_SEGMENTS, high, e1, s->across, up, reach, 0.0f, true);
    top_out   = ring(m, HAT_SEGMENTS, high, e1, s->across, up, reach, 0.0f, true);
    top_in    = ring(m, HAT_SEGMENTS, high, e1, s->across, up, radius, 0.0f, true);
    under_out = ring(m, HAT_SEGMENTS, low, e1, s->across, up, reach, 0.0f, true);
    under_in  = ring(m, HAT_SEGMENTS, low, e1, s->across, up, BRIM_TUCK * radius, 0.0f, true);
    /* The two flat rings face straight up and straight down. */
    for (i = 0; i < HAT_SEGMENTS; ++i) {
        memcpy(m->normal[top_out + i], up, sizeof m->normal[0]);
        memcpy(m->normal[top_in + i], up, sizeof m->normal[0]);
        memcpy(m->normal[under_out + i], down, sizeof m->normal[0]);
        memcpy(m->normal[under_in + i], down, sizeof m->normal[0]);
    }
    band(m, wall_low, wall_high, HAT_SEGMENTS);
    band(m, top_out, top_in, HAT_SEGMENTS);
    band(m, under_out, under_in, HAT_SEGMENTS);
}

/* The tube: a ring square to the curve at each of its points, the normals leaning toward the tip
 * by the taper's slope, each vertex toned by how far its surface faces up or down, and a cap on
 * the tip facing along the curve. */
static void build_tube(hat_mesh_t *m, const hat_spine_t *s)
{
    uint32_t tip = HAT_TUBE_RINGS - 1u;
    float    slope = (s->radius[0] - s->radius[tip]) / s->length;
    uint32_t first = m->vertex_count;
    uint32_t cap;
    uint32_t i;
    uint32_t k;

    for (i = 0; i < HAT_TUBE_RINGS; ++i) {
        float e1[3];

        cross3(s->tangent[i], s->across, e1);
        (void)ring(m, HAT_SEGMENTS, s->centre[i], e1, s->across, s->tangent[i], s->radius[i],
                   slope, false);
    }
    for (k = first; k < m->vertex_count; ++k) {
        float facing = dot3(m->normal[k], s->tangent[0]);

        m->tone[k] = (facing >= 0.0f) ? 1.0f + TONE_LIFT * facing
                                      : 1.0f + (1.0f - TONE_UNDER) * facing;
    }
    for (i = 0; i + 1u < HAT_TUBE_RINGS; ++i) {
        band(m, first + i * HAT_SEGMENTS, first + (i + 1u) * HAT_SEGMENTS, HAT_SEGMENTS);
    }
    cap = m->vertex_count;
    put(m, s->centre[tip], s->tangent[tip], false, 1.0f);
    fan(m, cap, first + tip * HAT_SEGMENTS, HAT_SEGMENTS);
}

static void build_bobble(hat_mesh_t *m, const hat_spine_t *s, const float e1[3])
{
    const float *up = s->tangent[0];
    const float  down[3] = { -up[0], -up[1], -up[2] };
    float        size = s->bobble_radius;
    float        lower[3];
    float        upper[3];
    float        pole[3];
    uint32_t     lower_ring;
    uint32_t     upper_ring;
    uint32_t     bottom;
    uint32_t     top;

    blend(-size * sinf(BOBBLE_LATITUDE), up, 0.0f, up, s->bobble, lower);
    blend(size * sinf(BOBBLE_LATITUDE), up, 0.0f, up, s->bobble, upper);
    lower_ring = ring(m, HAT_BOBBLE_SEGMENTS, lower, e1, s->across, up,
                      size * cosf(BOBBLE_LATITUDE), -tanf(BOBBLE_LATITUDE), true);
    upper_ring = ring(m, HAT_BOBBLE_SEGMENTS, upper, e1, s->across, up,
                      size * cosf(BOBBLE_LATITUDE), tanf(BOBBLE_LATITUDE), true);
    bottom = m->vertex_count;
    blend(-size, up, 0.0f, up, s->bobble, pole);
    put(m, pole, down, true, 1.0f);
    top = m->vertex_count;
    blend(size, up, 0.0f, up, s->bobble, pole);
    put(m, pole, up, true, 1.0f);
    fan(m, bottom, lower_ring, HAT_BOBBLE_SEGMENTS);
    band(m, lower_ring, upper_ring, HAT_BOBBLE_SEGMENTS);
    fan(m, top, upper_ring, HAT_BOBBLE_SEGMENTS);
}

bool hat_build(const hat_anchor_t *anchor, const float up[3], const float forward[3],
               const hat_style_t *style, hat_mesh_t *out)
{
    hat_spine_t s;
    float       e1[3];

    if (!hat_spine(anchor, up, forward, style, &s)) {
        return false;
    }
    cross3(s.tangent[0], s.across, e1);
    out->vertex_count = 0;
    out->index_count  = 0;
    build_brim(out, &s, e1);
    build_tube(out, &s);
    build_bobble(out, &s, e1);
    return out->vertex_count == HAT_VERTICES && out->index_count == HAT_INDICES;
}
