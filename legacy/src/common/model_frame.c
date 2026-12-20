/* model_frame.c: see model_frame.h. */
#include "common/model_frame.h"

#include "common/numeric.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* What a surface turned fully away from the eye keeps of its colour. */
#define FACING_LEAST 0.6f

bool model_unit(float v[3])
{
    float length = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);

    if (!(length > 1e-12f) || !numeric_is_finite(length) || !numeric_is_finite(v[0]) ||
        !numeric_is_finite(v[1]) || !numeric_is_finite(v[2])) {
        return false;
    }
    v[0] /= length;
    v[1] /= length;
    v[2] /= length;
    return true;
}

/* The rotation of a after b, three rows each: row j of the result is a applied to row j of b. */
static void compose_rotation(const float a[9], const float b[9], float out[9])
{
    int j;
    int i;

    for (j = 0; j < 3; ++j) {
        for (i = 0; i < 3; ++i) {
            out[3 * j + i] = b[3 * j] * a[i] + b[3 * j + 1] * a[3 + i] + b[3 * j + 2] * a[6 + i];
        }
    }
}

void model_compose(const float a[12], const float b[12], float out[12])
{
    int i;

    compose_rotation(a, b, out);
    for (i = 0; i < 3; ++i) {
        out[9 + i] = b[9] * a[i] + b[10] * a[3 + i] + b[11] * a[6 + i] + a[9 + i];
    }
}

void model_transform(const float m[12], const float point[3], float out[3])
{
    int i;

    for (i = 0; i < 3; ++i) {
        out[i] = m[i] * point[0] + m[3 + i] * point[1] + m[6 + i] * point[2] + m[9 + i];
    }
}

bool model_turn(const float m[12], const float direction_in[3], float out[3])
{
    int i;

    for (i = 0; i < 3; ++i) {
        out[i] = m[i] * direction_in[0] + m[3 + i] * direction_in[1] + m[6 + i] * direction_in[2];
    }
    return model_unit(out);
}

bool model_light(const uint32_t *colours, uint32_t count, float light[3])
{
    uint32_t sum[3] = { 0u, 0u, 0u };
    uint32_t taken = 0;
    uint32_t i;

    if (colours == NULL) {
        return false;
    }
    for (i = 0; i < count; ++i) {
        uint32_t word = colours[i];

        if ((word >> 24) == 0xFFu) {
            sum[0] += (word >> 16) & 0xFFu;
            sum[1] += (word >> 8) & 0xFFu;
            sum[2] += word & 0xFFu;
            ++taken;
        }
    }
    if (taken == 0u) {
        return false;
    }
    for (i = 0; i < 3; ++i) {
        light[i] = (float)sum[i] / ((float)taken * 255.0f);
    }
    return true;
}

static uint32_t channel(float base, float light, float shade)
{
    return (uint32_t)numeric_clamp(floorf(base * numeric_clamp(light, 0.0f, 1.0f) * shade + 0.5f),
                                   0.0f, 255.0f);
}

uint32_t model_shade(const float base[3], const float light[3], float facing, float tone)
{
    float shade = FACING_LEAST + (1.0f - FACING_LEAST) * numeric_clamp(facing, 0.0f, 1.0f);

    if (tone > 0.0f && numeric_is_finite(tone)) {
        shade *= tone;
    }
    return (channel(base[0], light[0], shade) << 16) | (channel(base[1], light[1], shade) << 8) |
           channel(base[2], light[2], shade);
}

uint32_t model_keep(const uint16_t *index, uint32_t count, const float *depth,
                  uint32_t vertex_count, float nearest, uint16_t *out)
{
    uint32_t kept = 0;
    uint32_t t;

    for (t = 0; t + 3u <= count; t += 3u) {
        bool keep = true;
        int  k;

        for (k = 0; k < 3 && keep; ++k) {
            uint16_t v = index[t + (uint32_t)k];

            keep = v < vertex_count && depth[v] >= nearest;
        }
        if (keep) {
            memcpy(&out[kept], &index[t], 3u * sizeof index[0]);
            kept += 3u;
        }
    }
    return kept;
}
