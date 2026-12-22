/* sky_procedural.c: see sky_procedural.h. Each style's own numbers are in sky_procedural_styles.c.
 *
 * Everything here is a function of a direction and of numbers hashed from the request, and nothing
 * else: no rand(), no clock, no state kept between calls. That is what makes the same request the
 * same sky, and what makes the faces meet, because the colour of a direction cannot depend on
 * which face asked for it.
 */
#include "sky_procedural.h"

#include "sky_cube.h"
#include "sky_procedural_styles.h"
#include "sky_reach.h"

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define DEG_TO_RAD 0.017453293f
#define TWO_PI     6.2831853f

/* The ground side of the sky, when there is no fog colour to use, at its darkest. */
#define BELOW_DARKEST 0.7f

/* Clouds are a flat ceiling seen in perspective: a direction meets it at (x, y) / (z + lift). That
 * is what squashes them towards the horizon. The lift keeps the far ceiling finite at the horizon
 * itself, and the layer is still a function of the direction alone, so it has no seams. */
#define CLOUD_LIFT    0.1f
/* Below eye level the clouds are read this far along the noise, so they are clouds of their own
 * rather than the ones above in a mirror. They thin out to nothing at eye level on both sides, so
 * the change does not show. */
#define CLOUD_UNDER   97.0f
#define CLOUD_OCTAVES 5u

/* Stars sit in cells of a grid laid through the sphere, at most one a cell and kept off the cell's
 * walls, so a star is never cut in two by a cell boundary. A cell is about four texels across, and
 * a star at most about one and a half. */
#define STAR_CELLS  32.0f
#define STAR_RADIUS 0.25f

/* Two faces work out the same edge direction by different arithmetic, which can disagree in the
 * last bit. Rounding the direction to this grid first gives both the same number. */
#define DIRECTION_SNAP 65536.0f

/* A 16-bit frame buffer keeps 5 or 6 bits a channel, so a smooth gradient shows bands 8 levels
 * apart. A spread of one such step breaks them up. */
#define DITHER_SPREAD 8.0f

typedef struct rgb {
    float r;
    float g;
    float b;
} rgb_t;

typedef struct body_place {
    sky_body_kind_t kind;
    float           at[3];
    float           right[3];   /* across the disc, as it is seen */
    float           up[3];
    float           light[3];   /* where a moon or planet is lit from, in the disc's own frame */
    float           radius;     /* the sine of the angular radius */
    float           glow_width;
    float           glow_strength;
    rgb_t           colour;
    rgb_t           accent;
    rgb_t           glow;
    uint32_t        seed;
} body_place_t;

typedef struct scene {
    const sky_style_t *style;
    rgb_t              zenith;
    rgb_t              horizon;
    rgb_t              cloud_lit;
    rgb_t              cloud_shade;
    rgb_t              fog;
    bool               fog_known;
    float              cloud_offset[3];
    uint32_t           star_seed;
    sky_reach_t        reach;
    body_place_t       body[SKY_STYLE_BODIES];
} scene_t;

static const float BAYER[4][4] = {
    { 0.0f, 8.0f, 2.0f, 10.0f }, { 12.0f, 4.0f, 14.0f, 6.0f },
    { 3.0f, 11.0f, 1.0f, 9.0f }, { 15.0f, 7.0f, 13.0f, 5.0f },
};

static uint32_t hash32(uint32_t x)
{
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}

static uint32_t hash_cell(int32_t x, int32_t y, int32_t z, uint32_t seed)
{
    uint32_t h = hash32(seed ^ (uint32_t)x);

    h = hash32(h ^ (uint32_t)y);
    return hash32(h ^ (uint32_t)z);
}

static float unit_of(uint32_t h)
{
    return (float)(h >> 8) * (1.0f / 16777216.0f);
}

static float clamp01(float x)
{
    return (x < 0.0f) ? 0.0f : ((x > 1.0f) ? 1.0f : x);
}

static float smooth(float edge0, float edge1, float x)
{
    float t = clamp01((x - edge0) / (edge1 - edge0));

    return t * t * (3.0f - 2.0f * t);
}

static float dot3(const float *a, const float *b)
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static rgb_t rgb_of(uint32_t packed)
{
    rgb_t c;

    c.r = (float)((packed >> 16) & 0xFFu) / 255.0f;
    c.g = (float)((packed >> 8) & 0xFFu) / 255.0f;
    c.b = (float)(packed & 0xFFu) / 255.0f;
    return c;
}

static rgb_t mix(rgb_t a, rgb_t b, float t)
{
    a.r += (b.r - a.r) * t;
    a.g += (b.g - a.g) * t;
    a.b += (b.b - a.b) * t;
    return a;
}

static rgb_t add_scaled(rgb_t a, rgb_t b, float scale)
{
    a.r += b.r * scale;
    a.g += b.g * scale;
    a.b += b.b * scale;
    return a;
}

static uint32_t channel(float value, float dither)
{
    float v = floorf(value * 255.0f + dither + 0.5f);

    if (!(v > 0.0f)) {
        return 0u;      /* NaN lands here too */
    }
    return (v >= 255.0f) ? 255u : (uint32_t)v;
}

static uint32_t pack(rgb_t c, float dither)
{
    return 0xFF000000u | (channel(c.r, dither) << 16) | (channel(c.g, dither) << 8) |
           channel(c.b, dither);
}

/* Value noise on a lattice, 0 to 1, smooth between the lattice points. */
static float value_noise(float x, float y, float z)
{
    float   fx = floorf(x);
    float   fy = floorf(y);
    float   fz = floorf(z);
    int32_t ix = (int32_t)fx;
    int32_t iy = (int32_t)fy;
    int32_t iz = (int32_t)fz;
    float   tx = x - fx;
    float   ty = y - fy;
    float   tz = z - fz;
    float   corner[8];
    float   edge[4];
    int32_t i;

    tx = tx * tx * (3.0f - 2.0f * tx);
    ty = ty * ty * (3.0f - 2.0f * ty);
    tz = tz * tz * (3.0f - 2.0f * tz);
    for (i = 0; i < 8; ++i) {
        corner[i] = unit_of(hash_cell(ix + (i & 1), iy + ((i >> 1) & 1), iz + (i >> 2), 0x5EEDu));
    }
    for (i = 0; i < 4; ++i) {
        edge[i] = corner[i * 2] + (corner[i * 2 + 1] - corner[i * 2]) * tx;
    }
    edge[0] += (edge[1] - edge[0]) * ty;
    edge[2] += (edge[3] - edge[2]) * ty;
    return edge[0] + (edge[2] - edge[0]) * tz;
}

/* A few octaves of the above, each turned a little against the last so the lattice does not line
 * up into visible rows. 0 to 1, about 0.5 on average. */
static float fractal(float x, float y, float z, uint32_t octaves)
{
    float    sum = 0.0f;
    float    weight = 0.0f;
    float    amplitude = 1.0f;
    uint32_t i;

    for (i = 0; i < octaves; ++i) {
        float turned = x * 0.8f - y * 0.6f;

        sum += value_noise(x, y, z) * amplitude;
        weight += amplitude;
        amplitude *= 0.5f;
        y = (x * 0.6f + y * 0.8f) * 2.03f;
        x = turned * 2.03f;
        z = z * 2.03f + 1.7f;
    }
    return sum / weight;
}

static void place_body(const sky_body_t *body, float azimuth, float lift, uint32_t seed,
                       body_place_t *out)
{
    float a = azimuth + body->azimuth_offset_deg * DEG_TO_RAD;
    float e = (body->elevation_min_deg +
               (body->elevation_max_deg - body->elevation_min_deg) * lift) * DEG_TO_RAD;
    float l = body->light_deg * DEG_TO_RAD;

    out->kind = body->kind;
    out->at[0] = sinf(a) * cosf(e);
    out->at[1] = cosf(a) * cosf(e);
    out->at[2] = sinf(e);
    out->right[0] = cosf(a);
    out->right[1] = -sinf(a);
    out->right[2] = 0.0f;
    out->up[0] = -sinf(a) * sinf(e);      /* right crossed with at */
    out->up[1] = -cosf(a) * sinf(e);
    out->up[2] = cosf(e);
    out->light[0] = sinf(l) * 0.94f;      /* a little from below, as from a sun lower down */
    out->light[1] = -0.34f;
    out->light[2] = cosf(l) * 0.94f;
    out->radius = sinf(body->radius_deg * DEG_TO_RAD);
    out->glow_width = body->glow_width_deg * DEG_TO_RAD;
    out->glow_strength = body->glow_strength;
    out->colour = rgb_of(body->colour);
    out->accent = rgb_of(body->accent);
    out->glow = rgb_of(body->glow);
    out->seed = seed;
}

static bool scene_prepare(const sky_procedural_request_t *request, scene_t *scene)
{
    const sky_style_t *style = sky_procedural_style_entry(request->style);
    uint32_t           variation = request->variation;
    uint32_t           seed;
    float              azimuth;
    float              lift;
    uint32_t           i;

    if (style == NULL) {
        return false;
    }
    if (variation < SKY_PROCEDURAL_VARIATION_MIN) {
        variation = SKY_PROCEDURAL_VARIATION_MIN;
    }
    if (variation > SKY_PROCEDURAL_VARIATION_MAX) {
        variation = SKY_PROCEDURAL_VARIATION_MAX;
    }
    memset(scene, 0, sizeof *scene);
    seed = hash32(hash32(variation) ^ (request->style * 0x9E3779B9u));
    scene->style = style;
    scene->zenith = rgb_of(style->zenith);
    scene->horizon = rgb_of(style->horizon);
    scene->cloud_lit = rgb_of(style->cloud_lit);
    scene->cloud_shade = rgb_of(style->cloud_shade);
    scene->fog = rgb_of(request->fog_rgb);
    scene->fog_known = request->fog_known;
    scene->reach = sky_reach_of(request->reach_deg);
    for (i = 0; i < 3u; ++i) {
        scene->cloud_offset[i] = unit_of(hash32(seed ^ (0xC10Du + i))) * 512.0f;
    }
    scene->star_seed = hash32(seed ^ 0x57A2u);
    azimuth = unit_of(hash32(seed ^ 0xA21Bu)) * TWO_PI;
    lift = unit_of(hash32(seed ^ 0x11F7u));     /* shared, so twin bodies keep their spacing */
    for (i = 0; i < SKY_STYLE_BODIES; ++i) {
        place_body(&style->body[i], azimuth, lift, hash32(seed ^ (0xB0D7u + i)), &scene->body[i]);
    }
    return true;
}

/* The light every body spreads round itself: a tight glow and a wide, faint one. */
static rgb_t glow_of(const scene_t *scene, const float *d)
{
    rgb_t    glow = { 0.0f, 0.0f, 0.0f };
    uint32_t i;

    for (i = 0; i < SKY_STYLE_BODIES; ++i) {
        const body_place_t *body = &scene->body[i];
        float               apart;
        float               amount;

        if (body->kind == SKY_BODY_NONE) {
            continue;
        }
        apart = sqrtf(fmaxf(0.0f, 2.0f - 2.0f * dot3(d, body->at)));
        amount = expf(-apart / body->glow_width) + 0.25f * expf(-apart / (body->glow_width * 4.0f));
        glow = add_scaled(glow, body->glow, body->glow_strength * amount);
    }
    return glow;
}

/* A moon's or planet's own surface at a point on its disc, lit from its light direction. */
static rgb_t surface_of(const body_place_t *body, float x, float y, float z)
{
    float lit = fmaxf(0.0f, x * body->light[0] + y * body->light[1] + z * body->light[2]);
    float offset = (float)(body->seed & 0xFFu);
    rgb_t surface;

    if (body->kind == SKY_BODY_PLANET) {
        float across = y * 0.96f + x * 0.28f;      /* bands tilted a little off level */
        float wobble = value_noise(x * 3.0f + offset, across * 14.0f, 0.5f);
        float band = 0.5f + 0.5f * sinf(across * 11.0f + wobble * 2.5f);

        surface = mix(body->colour, body->accent, band);
        surface = add_scaled(surface, body->glow, 0.5f * powf(1.0f - z, 3.0f) * lit);
    } else {
        float rough = fractal(x * 3.0f + offset, y * 3.0f, 2.5f, 3u);
        float seas = smooth(0.48f, 0.56f, rough);

        surface = mix(body->colour, add_scaled(body->colour, body->colour, -0.35f), seas);
    }
    lit = 0.05f + 0.95f * lit;
    surface.r *= lit;
    surface.g *= lit;
    surface.b *= lit;
    return surface;
}

/* A body's disc over the sky behind it, with a little of the sky's own light left over it for the
 * air in front. For a sun that share keeps the disc brighter than its own glow, which would
 * otherwise outshine the disc's edge and draw a dark ring round it. */
static rgb_t disc_over(const body_place_t *body, const float *d, rgb_t sky)
{
    float x;
    float y;
    float r2;
    float cover;

    if (body->kind == SKY_BODY_NONE || body->kind == SKY_BODY_GLOW || dot3(d, body->at) <= 0.0f) {
        return sky;
    }
    x = dot3(d, body->right) / body->radius;
    y = dot3(d, body->up) / body->radius;
    r2 = x * x + y * y;
    if (r2 >= 1.0f) {
        return sky;
    }
    if (body->kind == SKY_BODY_SUN) {
        cover = 1.0f - smooth(0.75f, 1.0f, sqrtf(r2));
        return mix(sky, add_scaled(body->colour, sky, 0.25f), cover);
    }
    cover = 1.0f - smooth(0.9f, 1.0f, sqrtf(r2));
    return mix(sky, add_scaled(surface_of(body, x, y, sqrtf(1.0f - r2)), sky, 0.3f), cover);
}

/* The star in this direction's cell, if it has one and the direction is near it. */
static rgb_t star_of(const scene_t *scene, const float *d)
{
    rgb_t    star = { 0.0f, 0.0f, 0.0f };
    float    p[3];
    int32_t  cell[3];
    uint32_t h;
    float    apart = 0.0f;
    float    bright;
    uint32_t i;

    for (i = 0; i < 3u; ++i) {
        p[i] = d[i] * STAR_CELLS;
        cell[i] = (int32_t)floorf(p[i]);
    }
    h = hash_cell(cell[0], cell[1], cell[2], scene->star_seed);
    if (unit_of(h) >= scene->style->star_density) {
        return star;
    }
    for (i = 0; i < 3u; ++i) {
        float jitter = unit_of(hash32(h ^ (0x51u + i)));
        float gap = p[i] - ((float)cell[i] + 0.28f + 0.44f * jitter);

        apart += gap * gap;
    }
    apart = sqrtf(apart) / STAR_RADIUS;
    if (apart >= 1.0f) {
        return star;
    }
    bright = unit_of(hash32(h ^ 0xB7u));
    bright = (0.25f + 0.75f * bright * bright * bright) * scene->style->star_brightness;
    bright *= (1.0f - apart) * (1.0f - apart);
    star.r = bright * (0.85f + 0.15f * unit_of(hash32(h ^ 0xC1u)));
    star.g = bright * 0.92f;
    star.b = bright;
    return star;
}

static rgb_t clouds_over(const scene_t *scene, const float *d, bool under, rgb_t sky, rgb_t glow)
{
    const sky_style_t *style = scene->style;
    float              reach = 1.0f / (d[2] + CLOUD_LIFT);
    float              threshold = 0.75f - style->cloud_cover * 0.5f;
    float              n;
    float              cover;
    float              thick;
    rgb_t              cloud;

    if (style->cloud_cover <= 0.0f) {
        return sky;
    }
    n = fractal(d[0] * reach * style->cloud_scale + scene->cloud_offset[0],
                d[1] * reach * style->cloud_scale + scene->cloud_offset[1],
                scene->cloud_offset[2] + (under ? CLOUD_UNDER : 0.0f), CLOUD_OCTAVES);
    cover = smooth(threshold, threshold + style->cloud_softness, n) * smooth(0.0f, 0.12f, d[2]);
    if (cover <= 0.0f) {
        return sky;
    }
    /* thickness across what is left above the threshold, so a sky that is all cloud still has
       thin parts and thick ones */
    thick = clamp01((n - threshold) / (0.85f - threshold));
    cloud = mix(scene->cloud_lit, scene->cloud_shade, thick);
    cloud = add_scaled(cloud, glow, style->cloud_sunlit);
    return mix(sky, cloud, cover);
}

/* The style's own colour in a direction, before any fog. At eye level this is the horizon colour
 * plus the glow, which is where the ground side starts. `d` is the real direction and `m` its
 * mirror (sky_reach.h), which is `d` itself at and above eye level: the gradient, the stars' haze
 * and the clouds are read in the mirror, the bodies, their glow and the stars in `d`. */
static rgb_t sky_above(const scene_t *scene, const float *d, const float *m)
{
    rgb_t    glow = glow_of(scene, d);
    rgb_t    sky = mix(scene->horizon, scene->zenith, powf(m[2], scene->style->gradient_power));
    uint32_t i;

    sky = add_scaled(sky, glow, 1.0f);
    if (scene->style->star_density > 0.0f) {
        sky = add_scaled(sky, star_of(scene, d), smooth(0.0f, 0.25f, m[2]));
    }
    for (i = 0; i < SKY_STYLE_BODIES; ++i) {
        sky = disc_over(&scene->body[i], d, sky);
    }
    return clouds_over(scene, m, sky_reach_is_below(d), sky, glow);
}

/* The colour of a unit direction, before the dither. Under the reach it is the fog colour, or
 * with no fog colour to use, the horizon darkening towards straight down. */
static rgb_t shade(const scene_t *scene, const float *d)
{
    float share = sky_reach_sky_share(&scene->reach, d[2]);
    rgb_t ground;
    float m[3];

    if (!scene->fog_known && scene->reach.degrees == 0u) {
        share = (d[2] > 0.0f) ? 1.0f : 0.0f;    /* the sky meets its own horizon colour there */
    }
    sky_reach_mirror(d, m);
    if (scene->fog_known) {
        ground = scene->fog;
    } else {
        ground = add_scaled(scene->horizon, glow_of(scene, d), 1.0f);
        ground = mix(ground, add_scaled(ground, ground, BELOW_DARKEST - 1.0f),
                     smooth(0.0f, 0.2f, scene->reach.fog_full - d[2]));
    }
    if (share <= 0.0f) {
        return ground;
    }
    if (share >= 1.0f) {
        return sky_above(scene, d, m);
    }
    return mix(ground, sky_above(scene, d, m), share);
}

/* Brings any direction to the unit sphere, by way of the cube, so the faces' edges agree. False
 * for a direction with no length or with a NaN in it. */
static bool settle(const float *direction, float *d)
{
    float    largest = fmaxf(fabsf(direction[0]), fmaxf(fabsf(direction[1]), fabsf(direction[2])));
    float    length;
    uint32_t i;

    if (!(largest > 0.0f) || !(largest < 1.0e30f)) {
        return false;
    }
    for (i = 0; i < 3u; ++i) {
        d[i] = floorf(direction[i] / largest * DIRECTION_SNAP + 0.5f) / DIRECTION_SNAP;
    }
    length = sqrtf(dot3(d, d));
    for (i = 0; i < 3u; ++i) {
        d[i] /= length;
    }
    return true;
}

uint32_t sky_procedural_style_count(void)
{
    return sky_procedural_style_table_count();
}

const char *sky_procedural_style_name(uint32_t style)
{
    const sky_style_t *entry = sky_procedural_style_entry(style);

    return (entry != NULL) ? entry->name : NULL;
}

/* A request for a style that does not exist answers opaque black. */
uint32_t sky_procedural_colour(const sky_procedural_request_t *request, const float *direction)
{
    scene_t scene;
    float   d[3];

    if (request == NULL || !scene_prepare(request, &scene)) {
        return 0xFF000000u;
    }
    if (direction == NULL || !settle(direction, d)) {
        return scene.fog_known ? (0xFF000000u | (request->fog_rgb & 0x00FFFFFFu))
                               : pack(scene.horizon, 0.0f);
    }
    return pack(shade(&scene, d), 0.0f);
}

static void paint_face(const scene_t *scene, sky_face_t face, uint32_t *pixels)
{
    const float step = 1.0f / (float)(SKY_PROCEDURAL_SIDE - 1u);
    uint32_t    x;
    uint32_t    y;

    for (y = 0; y < SKY_PROCEDURAL_SIDE; ++y) {
        for (x = 0; x < SKY_PROCEDURAL_SIDE; ++x) {
            float raw[3];
            float d[3];
            float dither = (BAYER[y & 3u][x & 3u] / 16.0f - 0.46875f) * DITHER_SPREAD;

            /* x / (side - 1), so an edge texel is on the cube's edge itself, one direction
               shared with the face beside it */
            sky_cube_direction(face, (float)x * step, (float)y * step, raw);
            if (!settle(raw, d)) {
                d[0] = 0.0f;      /* not reached: a cube point is never the origin */
                d[1] = 1.0f;
                d[2] = 0.0f;
            }
            pixels[y * SKY_PROCEDURAL_SIDE + x] = pack(shade(scene, d), dither);
        }
    }
}

bool sky_procedural_build(const sky_procedural_request_t *request, sky_data_t *out)
{
    scene_t  scene;
    uint32_t face;

    if (out == NULL) {
        return false;
    }
    memset(out, 0, sizeof *out);
    if (request == NULL || !scene_prepare(request, &scene)) {
        return false;
    }
    for (face = 0; face < (uint32_t)SKY_FACE_COUNT; ++face) {
        uint32_t *pixels = (uint32_t *)malloc((size_t)SKY_PROCEDURAL_SIDE *
                                              SKY_PROCEDURAL_SIDE * sizeof(uint32_t));

        if (pixels == NULL) {
            sky_data_free(out);
            return false;
        }
        out->face[face].pixels = pixels;
        out->face[face].width = SKY_PROCEDURAL_SIDE;
        out->face[face].height = SKY_PROCEDURAL_SIDE;
        paint_face(&scene, (sky_face_t)face, pixels);
    }
    return true;
}
