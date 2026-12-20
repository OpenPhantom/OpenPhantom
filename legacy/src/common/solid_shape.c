/* solid_shape.c: see solid_shape.h. */
#include "common/solid_shape.h"

#include "common/model_frame.h"

#include <math.h>
#include <string.h>

#define PI 3.14159265f

static void add(solid_list_t *list, const solid_vertex_t *a, const solid_vertex_t *b,
                const solid_vertex_t *c)
{
    if (list->count + 3u > list->room) {
        list->full = true;
        return;
    }
    list->vertex[list->count]      = *a;
    list->vertex[list->count + 1u] = *b;
    list->vertex[list->count + 2u] = *c;
    list->count += 3u;
}

static void cross(const float a[3], const float b[3], float out[3])
{
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

void solid_quad(solid_list_t *list, const float corner[4][3], uint32_t paint)
{
    solid_vertex_t v[4];
    float          along[3];
    float          across[3];
    float          normal[3];
    uint32_t       i;
    int            k;

    for (k = 0; k < 3; ++k) {
        along[k]  = corner[2][k] - corner[0][k];
        across[k] = corner[3][k] - corner[1][k];
    }
    cross(along, across, normal);
    (void)model_unit(normal);
    for (i = 0; i < 4u; ++i) {
        memcpy(v[i].position, corner[i], sizeof v[i].position);
        memcpy(v[i].normal, normal, sizeof v[i].normal);
        v[i].paint = paint;
    }
    add(list, &v[0], &v[1], &v[2]);
    add(list, &v[0], &v[2], &v[3]);
}

void solid_box(solid_list_t *list, const float low[3], const float high[3], uint32_t paint)
{
    /* Each face's corners, a bit an axis, in the order that faces outwards. */
    static const uint8_t FACE[6][4] = {
        { 0u, 4u, 6u, 2u }, { 1u, 3u, 7u, 5u }, { 0u, 1u, 5u, 4u },
        { 2u, 6u, 7u, 3u }, { 0u, 2u, 3u, 1u }, { 4u, 5u, 7u, 6u }
    };
    uint32_t face;

    for (face = 0; face < 6u; ++face) {
        float    corner[4][3];
        uint32_t i;
        uint32_t k;

        for (i = 0; i < 4u; ++i) {
            for (k = 0; k < 3u; ++k) {
                corner[i][k] = ((FACE[face][i] >> k) & 1u) != 0u ? high[k] : low[k];
            }
        }
        solid_quad(list, (const float (*)[3])corner, paint);
    }
}

void solid_ball(solid_list_t *list, const float middle[3], float radius, float flat,
                uint32_t sides, uint32_t rings, uint32_t paint)
{
    uint32_t ring;
    uint32_t side;

    for (ring = 0; ring < rings; ++ring) {
        for (side = 0; side < sides; ++side) {
            solid_vertex_t v[4];
            uint32_t       i;
            int            k;

            for (i = 0; i < 4u; ++i) {
                float down = PI * (float)(ring + (i >> 1)) / (float)rings;
                float round = 2.0f * PI * (float)(side + (i & 1u)) / (float)sides;
                float n[3];

                n[0] = sinf(down) * cosf(round);
                n[1] = sinf(down) * sinf(round);
                n[2] = cosf(down);
                for (k = 0; k < 3; ++k) {
                    v[i].position[k] = middle[k] + n[k] * radius * ((k == 2) ? flat : 1.0f);
                    v[i].normal[k]   = n[k] / ((k == 2) ? flat : 1.0f);
                }
                (void)model_unit(v[i].normal);
                v[i].paint = paint;
            }
            if (ring != 0u) {
                add(list, &v[0], &v[2], &v[1]);
            }
            if (ring + 1u != rings) {
                add(list, &v[1], &v[2], &v[3]);
            }
        }
    }
}

/* Two directions across `along`, which is a direction itself. */
static void frame_of(const float along[3], float side[3], float other[3])
{
    const float up[3] = { 0.0f, 0.0f, 1.0f };
    const float east[3] = { 1.0f, 0.0f, 0.0f };

    cross(along, (fabsf(along[2]) < 0.9f) ? up : east, side);
    (void)model_unit(side);
    cross(side, along, other);
}

void solid_tube(solid_list_t *list, const float from[3], const float to[3], float from_radius,
                float to_radius, uint32_t sides, uint32_t paint)
{
    float    along[3] = { to[0] - from[0], to[1] - from[1], to[2] - from[2] };
    float    length = sqrtf(along[0] * along[0] + along[1] * along[1] + along[2] * along[2]);
    float    u[3];
    float    w[3];
    uint32_t side;

    if (!model_unit(along)) {
        return;
    }
    frame_of(along, u, w);
    for (side = 0; side < sides; ++side) {
        solid_vertex_t v[4];
        solid_vertex_t cap[2][3];
        uint32_t       i;
        int            k;

        for (i = 0; i < 4u; ++i) {
            float round = 2.0f * PI * (float)(side + (i & 1u)) / (float)sides;
            float radius = (i < 2u) ? from_radius : to_radius;

            for (k = 0; k < 3; ++k) {
                float out = u[k] * cosf(round) + w[k] * sinf(round);

                v[i].position[k] = ((i < 2u) ? from[k] : to[k]) + out * radius;
                v[i].normal[k]   = out * length + along[k] * (from_radius - to_radius);
            }
            (void)model_unit(v[i].normal);
            v[i].paint = paint;
        }
        for (i = 0; i < 2u; ++i) {
            for (k = 0; k < 3; ++k) {
                cap[i][0].position[k] = (i == 0u) ? from[k] : to[k];
                cap[i][1].position[k] = v[i * 2u].position[k];
                cap[i][2].position[k] = v[i * 2u + 1u].position[k];
                cap[i][0].normal[k]   = (i == 0u) ? -along[k] : along[k];
                cap[i][1].normal[k]   = cap[i][0].normal[k];
                cap[i][2].normal[k]   = cap[i][0].normal[k];
            }
            cap[i][0].paint = paint;
            cap[i][1].paint = paint;
            cap[i][2].paint = paint;
        }
        if (from_radius > 0.0f) {
            add(list, &v[0], &v[1], &v[2]);
            add(list, &cap[0][0], &cap[0][2], &cap[0][1]);
        }
        if (to_radius > 0.0f) {
            add(list, &v[1], &v[3], &v[2]);
            add(list, &cap[1][0], &cap[1][1], &cap[1][2]);
        }
    }
}
