/* ball_burst.c: see ball_burst.h. */
#include "ball_burst.h"

#include "common/numeric.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define PI              3.14159265f

/* World units: the player stands a little under one unit tall. */
#define PUFF_SPEED      1.5f     /* how fast a puff leaves, slowed by the air */
#define PUFF_SLOWING    3.5f
#define PUFF_RISE       0.10f
#define PUFF_RADIUS     0.10f    /* as it bursts */
#define PUFF_SWELL      0.34f    /* and how much it has grown by the end */
#define PUFF_ALPHA      0.60f

#define LUMP_SPEED      1.1f
#define LUMP_SPEED_MORE 1.7f
#define LUMP_FALL       3.2f     /* units a second a second */
#define LUMP_RADIUS     0.011f
#define LUMP_MORE       0.016f
#define LUMP_ALPHA      0.95f
#define LUMP_LEAST_PX   1.0f

/* A piece is left out nearer than this, and fully seen a little further on. */
#define NEAR_CULL       0.6f
#define NEAR_FADE       1.1f

#define LIGHT_LEAST     0.34f
#define SNOW_WHITE      248.0f

static float unit_random(uint32_t *state)
{
    uint32_t x = *state;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return (float)(x & 0xFFFFu) / 65535.0f;
}

void ball_burst_start(ball_bursts_t *bursts, const float origin[3], const float light[3],
                      float size)
{
    ball_burst_t *slot = &bursts->burst[0];
    uint32_t      rgb = 0;
    uint32_t      i;
    int           k;

    if (!numeric_is_finite(origin[0]) || !numeric_is_finite(origin[1]) ||
        !numeric_is_finite(origin[2])) {
        return;
    }
    for (i = 0; i < BALL_BURST_MOST; ++i) {
        if (!bursts->burst[i].live) {
            slot = &bursts->burst[i];
            break;
        }
        if (bursts->burst[i].age > slot->age) {
            slot = &bursts->burst[i];
        }
    }
    for (k = 0; k < 3; ++k) {
        rgb = (rgb << 8) | (uint32_t)(SNOW_WHITE * numeric_clamp(light[k], LIGHT_LEAST, 1.0f));
    }
    memcpy(slot->origin, origin, sizeof slot->origin);
    slot->live = true;
    slot->age  = 0.0f;
    slot->size = numeric_clamp(size, 0.25f, 4.0f);
    slot->rgb  = rgb;
    slot->seed = (++bursts->started * 2654435761u) | 1u;   /* never 0, the generator's one trap */
}

void ball_burst_step(ball_bursts_t *bursts, float seconds)
{
    uint32_t i;

    if (!(seconds > 0.0f)) {
        return;
    }
    for (i = 0; i < BALL_BURST_MOST; ++i) {
        ball_burst_t *b = &bursts->burst[i];

        if (b->live) {
            b->age += seconds;
            b->live = b->age < BALL_BURST_SECONDS;
        }
    }
}

bool ball_burst_any(const ball_bursts_t *bursts)
{
    uint32_t i;

    for (i = 0; i < BALL_BURST_MOST; ++i) {
        if (bursts->burst[i].live) {
            return true;
        }
    }
    return false;
}

/* A random direction, mostly outwards and upwards: the ball hit something. */
static void direction(uint32_t *random, float out[3])
{
    float around = 2.0f * PI * unit_random(random);
    float up = -0.25f + 1.25f * unit_random(random);
    float flat = sqrtf(fmaxf(1.0f - up * up, 0.0f));

    out[0] = flat * cosf(around);
    out[1] = flat * sinf(around);
    out[2] = up;
}

/* A piece's middle on the screen. The depth it is tested at is `nearer` units closer to the eye,
 * so a puff resting on a floor is not cut along the line where the floor passes through it. */
static bool project(const world_view_t *view, const float point[3], float nearer, float alpha,
                    uint32_t rgb, world_tl_vertex_t *out, float *depth)
{
    float             camera[3];
    float             fade;
    uint32_t          level;
    world_tl_vertex_t front;

    world_to_camera(view->m, point, camera);
    if (!(camera[1] >= NEAR_CULL) || (view->vertex_fog && camera[1] > view->fog_far)) {
        return false;
    }
    fade  = numeric_clamp((camera[1] - NEAR_CULL) / (NEAR_FADE - NEAR_CULL), 0.0f, 1.0f);
    level = (uint32_t)numeric_clamp(floorf(alpha * fade * 255.0f + 0.5f), 0.0f, 255.0f);
    if (level == 0u || !world_project(view, camera, out)) {
        return false;
    }
    *depth = camera[1];
    out->specular = world_fog_specular(view, camera[1]);
    camera[1] = fmaxf(camera[1] - nearer, NEAR_CULL);
    if (world_project(view, camera, &front)) {
        out->sz = front.sz;
    }
    out->diffuse = (level << 24) | rgb;
    out->tu      = 0.0f;
    out->tv      = 0.0f;
    return true;
}

/* A disc, clear at the rim so that its edge is soft. */
static uint32_t build_puff(const world_tl_vertex_t *middle, float radius, world_tl_vertex_t *out)
{
    uint32_t count = 0;
    uint32_t s;

    for (s = 0; s < BALL_PUFF_SEGMENTS; ++s) {
        uint32_t e;

        out[count++] = *middle;
        for (e = 0; e < 2u; ++e) {
            float             around = 2.0f * PI * (float)(s + e) / (float)BALL_PUFF_SEGMENTS;
            world_tl_vertex_t rim = *middle;

            rim.sx      += radius * cosf(around);
            rim.sy      += radius * sinf(around);
            rim.diffuse &= 0x00FFFFFFu;
            out[count++] = rim;
        }
    }
    return count;
}

static uint32_t build_lump(const world_tl_vertex_t *middle, float radius, world_tl_vertex_t *out)
{
    static const float CORNER[6][2] = {
        { 0.0f, -1.0f }, { 1.0f, 0.0f }, { 0.0f, 1.0f },
        { 0.0f, -1.0f }, { 0.0f, 1.0f }, { -1.0f, 0.0f }
    };
    uint32_t i;

    for (i = 0; i < 6u; ++i) {
        out[i]     = *middle;
        out[i].sx += radius * CORNER[i][0];
        out[i].sy += radius * CORNER[i][1];
    }
    return 6u;
}

uint32_t ball_burst_build(const ball_burst_t *burst, const world_view_t *view,
                          world_tl_vertex_t *out)
{
    uint32_t random = burst->seed;
    float    t = burst->age;
    float    left = 1.0f - t / BALL_BURST_SECONDS;
    float    spread = 1.0f - expf(-PUFF_SLOWING * t);    /* 0 as it bursts, towards 1 */
    uint32_t count = 0;
    uint32_t i;

    if (!burst->live || !(left > 0.0f)) {
        return 0u;
    }
    for (i = 0; i < BALL_PUFFS; ++i) {
        float             speed = burst->size * PUFF_SPEED * (0.3f + 0.7f * unit_random(&random));
        float             radius = burst->size * (0.7f + 0.6f * unit_random(&random)) *
                                   (PUFF_RADIUS + PUFF_SWELL * spread);
        float             far_out = speed * spread / PUFF_SLOWING;
        float             way[3];
        float             point[3];
        float             depth;
        world_tl_vertex_t middle;

        direction(&random, way);
        point[0] = burst->origin[0] + way[0] * far_out;
        point[1] = burst->origin[1] + way[1] * far_out;
        point[2] = burst->origin[2] + way[2] * far_out + PUFF_RISE * t;
        if (project(view, point, radius, PUFF_ALPHA * left * left, burst->rgb, &middle,
                    &depth)) {
            count += build_puff(&middle, view->focal * radius / depth, &out[count]);
        }
    }
    for (i = 0; i < BALL_LUMPS; ++i) {
        float             speed = burst->size *
                                  (LUMP_SPEED + LUMP_SPEED_MORE * unit_random(&random));
        float             radius = LUMP_RADIUS + LUMP_MORE * unit_random(&random);
        float             way[3];
        float             point[3];
        float             depth;
        world_tl_vertex_t middle;

        direction(&random, way);
        point[0] = burst->origin[0] + way[0] * speed * t;
        point[1] = burst->origin[1] + way[1] * speed * t;
        point[2] = burst->origin[2] + way[2] * speed * t - 0.5f * LUMP_FALL * t * t;
        if (project(view, point, radius, LUMP_ALPHA * numeric_clamp(left * 2.5f, 0.0f, 1.0f),
                    burst->rgb, &middle, &depth)) {
            count += build_lump(&middle, fmaxf(view->focal * radius / depth, LUMP_LEAST_PX),
                                &out[count]);
        }
    }
    return count;
}
