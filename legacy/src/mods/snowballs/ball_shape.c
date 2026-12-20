/* ball_shape.c: see ball_shape.h. */
#include "ball_shape.h"

#include "common/numeric.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#define PI         3.14159265f

/* How far out a vertex stands: the least keeps every face outside the unit sphere at this many
 * segments, the rest is the lump. */
#define OUT_LEAST  1.12f
#define OUT_LUMP   0.08f

#define TONE_LEAST 0.88f

/* A fixed uneven number from 0 to 1 for vertex `n`: the same ball every time. */
static float uneven(uint32_t n, uint32_t salt)
{
    uint32_t h = ((n + 1u) * 2654435761u) ^ salt;

    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    return (float)(h & 0xFFFFu) / 65535.0f;
}

static void place(ball_mesh_t *mesh, uint32_t n, float x, float y, float z)
{
    float out = OUT_LEAST + OUT_LUMP * uneven(n, 0x51u);

    mesh->normal[n][0]   = x;
    mesh->normal[n][1]   = y;
    mesh->normal[n][2]   = z;
    mesh->position[n][0] = x * out;
    mesh->position[n][1] = y * out;
    mesh->position[n][2] = z * out;
    mesh->tone[n]        = TONE_LEAST + (1.0f - TONE_LEAST) * uneven(n, 0xA7u);
}

static uint32_t triangle(ball_mesh_t *mesh, uint32_t at, uint32_t a, uint32_t b, uint32_t c)
{
    mesh->index[at]      = (uint16_t)a;
    mesh->index[at + 1u] = (uint16_t)b;
    mesh->index[at + 2u] = (uint16_t)c;
    return at + 3u;
}

void ball_shape_build(ball_mesh_t *mesh)
{
    const uint32_t top = BALL_SEGMENTS * BALL_RINGS;
    const uint32_t bottom = top + 1u;
    const uint32_t last = BALL_SEGMENTS * (BALL_RINGS - 1u);
    uint32_t       at = 0;
    uint32_t       ring;
    uint32_t       s;

    for (ring = 0; ring < BALL_RINGS; ++ring) {
        float polar = PI * (float)(ring + 1u) / (float)(BALL_RINGS + 1u);

        for (s = 0; s < BALL_SEGMENTS; ++s) {
            float around = 2.0f * PI * (float)s / (float)BALL_SEGMENTS;

            place(mesh, ring * BALL_SEGMENTS + s, sinf(polar) * cosf(around),
                  sinf(polar) * sinf(around), cosf(polar));
        }
    }
    place(mesh, top, 0.0f, 0.0f, 1.0f);
    place(mesh, bottom, 0.0f, 0.0f, -1.0f);
    for (s = 0; s < BALL_SEGMENTS; ++s) {
        uint32_t next = (s + 1u) % BALL_SEGMENTS;

        at = triangle(mesh, at, top, s, next);
        for (ring = 0; ring + 1u < BALL_RINGS; ++ring) {
            uint32_t here = ring * BALL_SEGMENTS;
            uint32_t below = here + BALL_SEGMENTS;

            at = triangle(mesh, at, here + s, below + s, below + next);
            at = triangle(mesh, at, here + s, below + next, here + next);
        }
        at = triangle(mesh, at, bottom, last + next, last + s);
    }
}

bool ball_shape_measure(const float (*points)[3], uint32_t count, float middle[3],
                        float *radius)
{
    float    least[3];
    float    most[3];
    float    furthest = 0.0f;
    uint32_t i;
    int      k;

    if (count == 0u) {
        return false;
    }
    for (k = 0; k < 3; ++k) {
        least[k] = points[0][k];
        most[k]  = points[0][k];
    }
    for (i = 0; i < count; ++i) {
        for (k = 0; k < 3; ++k) {
            if (!numeric_is_finite(points[i][k])) {
                return false;
            }
            least[k] = fminf(least[k], points[i][k]);
            most[k]  = fmaxf(most[k], points[i][k]);
        }
    }
    for (k = 0; k < 3; ++k) {
        middle[k] = (least[k] + most[k]) * 0.5f;
    }
    for (i = 0; i < count; ++i) {
        float dx = points[i][0] - middle[0];
        float dy = points[i][1] - middle[1];
        float dz = points[i][2] - middle[2];

        furthest = fmaxf(furthest, dx * dx + dy * dy + dz * dz);
    }
    *radius = sqrtf(furthest);
    return *radius > 0.0f && numeric_is_finite(*radius);
}
