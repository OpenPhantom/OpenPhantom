/* hat_shape.c: see hat_shape.h.
 *
 * The proportions come from a census of the 303 models in the retail archive: 158 have a node
 * named exactly "head", each with a drawn mesh of 7 to 81 vertices. Most heads stand on their
 * node's +z; a few lean by 10 to 34 degrees at rest (21b, sithrace, wookband and njgsit1 the
 * most), so the up axis is carried back through the rest chain.
 */
#include "hat_shape.h"

#include "hat_frame.h"

#include "common/numeric.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* The anchor. The centre is the mean of the vertices in the top 35% of the head. The radius is
 * the widest a vertex stands from that axis in the top 45%, grown by 8% so the brim clears the
 * head. Twelve of the 122 distinct head models have no vertex 25 to 45% below the top at all (the
 * battle droids, the R2 units, the pit droid among them), so the band starts at the top; and the
 * pit droid's top 45% is one point on the axis, so half the widest in the top 60% is the floor. */
#define TOP_SHARE        0.35f
#define BAND_SHARE       0.45f
#define WIDE_SHARE       0.60f
#define WIDE_FLOOR       0.5f
#define RADIUS_GROWTH    1.08f

/* Models with a head node that are not a character: the turret, the statue, the vehicles. Their
 * riders and drivers are part of the vehicle's model. Droids that are characters keep a hat. */
static const char *const SKIPPED[] = {
    "popgun.3do",    /* the turret */
    "statue1.3do",
    "stap.3do",      /* the STAP, its battle droid rider built in */
    "sebulpod.3do",  /* Sebulba in his podracer */
    "anakpod.3do",   /* Anakin in his podracer */
    "corbus.3do",    /* the Coruscant bus and taxi with their drivers */
    "cortaxi.3do"
};

static bool finite3(const float v[3])
{
    return numeric_is_finite(v[0]) && numeric_is_finite(v[1]) && numeric_is_finite(v[2]);
}

static float dot3(const float a[3], const float b[3])
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

bool hat_node_is_head(const char *name, size_t size)
{
    return name != NULL && size >= 5u && memcmp(name, "head", 5u) == 0;
}

static char lower(char c)
{
    return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
}

/* `name` within `size` equals `wanted` (lower case, terminated) without regard to case. */
static bool same_name(const char *name, size_t size, const char *wanted)
{
    size_t i;

    for (i = 0; i < size; ++i) {
        if (lower(name[i]) != wanted[i]) {
            return false;
        }
        if (wanted[i] == '\0') {
            return true;
        }
    }
    return false;
}

bool hat_model_wears(const char *name, size_t size)
{
    size_t i;

    if (name == NULL) {
        return false;
    }
    for (i = 0; i < sizeof SKIPPED / sizeof SKIPPED[0]; ++i) {
        if (same_name(name, size, SKIPPED[i])) {
            return false;
        }
    }
    return true;
}

bool hat_axes(const float (*rest)[12], uint32_t count, float up[3], float forward[3])
{
    float    chain[12];
    float    next[12];
    float    along;
    uint32_t n;
    int      i;

    if (rest == NULL || count == 0u) {
        return false;
    }
    memcpy(chain, rest[0], sizeof chain);
    for (n = 1; n < count; ++n) {
        model_compose(chain, rest[n], next);
        memcpy(chain, next, sizeof chain);
    }
    /* The rows are the images of the head's three axes in the world, so a world direction comes
     * back into the head's frame through the transpose: its dot with each row. */
    for (i = 0; i < 3; ++i) {
        up[i]      = chain[3 * i + 2];
        forward[i] = chain[3 * i + 1];
    }
    if (!model_unit(up)) {
        return false;
    }
    along = dot3(forward, up);
    for (i = 0; i < 3; ++i) {
        forward[i] -= along * up[i];
    }
    return model_unit(forward);
}

/* How far `p` stands from the axis through `centre` along `up`. */
static float off_axis(const float p[3], const float centre[3], const float up[3])
{
    float q[3] = { p[0] - centre[0], p[1] - centre[1], p[2] - centre[2] };
    float along = dot3(q, up);
    float square = dot3(q, q) - along * along;

    return (square > 0.0f) ? sqrtf(square) : 0.0f;
}

/* The highest and lowest vertex along `up`. */
static void extent(const float (*v)[3], uint32_t count, const float up[3], float *top,
                   float *bottom)
{
    uint32_t i;

    *top    = dot3(v[0], up);
    *bottom = *top;
    for (i = 1; i < count; ++i) {
        float d = dot3(v[i], up);

        *top    = (d > *top) ? d : *top;
        *bottom = (d < *bottom) ? d : *bottom;
    }
}

/* The widest a vertex at or above `floor` along `up` stands from the axis. */
static float widest(const float (*v)[3], uint32_t count, const float up[3], const float axis[3],
                    float floor)
{
    float    most = 0.0f;
    uint32_t i;

    for (i = 0; i < count; ++i) {
        float r = off_axis(v[i], axis, up);

        if (dot3(v[i], up) >= floor && r > most) {
            most = r;
        }
    }
    return most;
}

bool hat_anchor_from_head(const float (*vertices)[3], uint32_t count, const float up_in[3],
                          hat_anchor_t *out)
{
    float    up[3] = { up_in[0], up_in[1], up_in[2] };
    float    sum[3] = { 0.0f, 0.0f, 0.0f };
    float    top;
    float    bottom;
    float    height;
    float    along;
    float    band;
    uint32_t taken = 0;
    uint32_t i;
    int      k;

    if (vertices == NULL || count == 0u || count > HAT_HEAD_MOST_VERTICES || !model_unit(up)) {
        return false;
    }
    for (i = 0; i < count; ++i) {
        if (!finite3(vertices[i])) {
            return false;
        }
    }
    extent(vertices, count, up, &top, &bottom);
    height = top - bottom;
    if (!(height > 1e-6f) || !numeric_is_finite(height)) {
        return false;
    }
    for (i = 0; i < count; ++i) {
        if (dot3(vertices[i], up) >= top - TOP_SHARE * height) {
            for (k = 0; k < 3; ++k) {
                sum[k] += vertices[i][k];
            }
            ++taken;
        }
    }
    /* The mean, slid along the axis to the height of the top. */
    for (k = 0; k < 3; ++k) {
        sum[k] /= (float)taken;
    }
    along = top - dot3(sum, up);
    for (k = 0; k < 3; ++k) {
        out->centre[k] = sum[k] + along * up[k];
    }
    band = widest(vertices, count, up, out->centre, top - BAND_SHARE * height);
    band = fmaxf(band, WIDE_FLOOR * widest(vertices, count, up, out->centre,
                                           top - WIDE_SHARE * height));
    out->height = height;
    out->radius = band * RADIUS_GROWTH;
    return out->radius > 1e-6f && numeric_is_finite(out->radius) && finite3(out->centre);
}
