/* ball_sound.c: see ball_sound.h. */
#include "ball_sound.h"

#include "common/made_wave.h"
#include "common/numeric.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define TWO_PI          6.2831853f
#define ATTACK          0.002f      /* seconds, so the start does not click */
#define FADE_OUT        0.03f

#define THUMP_LOW       58.0f       /* Hz; it falls to this from THUMP_LOW + THUMP_DROP */
#define THUMP_DROP      95.0f
#define GRAINS          240.0f      /* a second, at the start */
#define GRAIN_LIFE      0.0025f

/* One part of a sound: how loud it starts, and how fast it dies away in seconds at a size of 1. */
typedef struct part {
    float level;
    float life;
} part_t;

/* What a sound is mixed from. The peaks are rounded off as hard as `drive` says, so that the body
 * of it is heard beside the game's own sounds and not only its first instant. */
typedef struct mix {
    float  seconds;
    float  peak;
    float  drive;
    part_t thump;
    part_t rush;
    part_t crunch;
    part_t powder;
} mix_t;

static const mix_t BURST = {
    .seconds = 0.65f, .peak = 24000.0f, .drive = 2.5f,
    .thump = { 0.75f, 0.050f }, .rush = { 1.50f, 0.060f },
    .crunch = { 1.30f, 0.130f }, .powder = { 0.35f, 0.170f }
};

/* A dull pat: less of the thump, which small speakers hardly play, a short rush and no powder. */
static const mix_t THUD = {
    .seconds = 0.22f, .peak = 17000.0f, .drive = 2.0f,
    .thump = { 0.50f, 0.030f }, .rush = { 2.00f, 0.028f },
    .crunch = { 1.40f, 0.045f }, .powder = { 0.0f, 1.0f }
};

static float random_unit(uint32_t *state)
{
    uint32_t x = *state;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return (float)(x & 0xFFFFu) / 65535.0f;
}

/* How far a one pole filter at `hz` moves towards its input each sample. */
static float pole(float hz)
{
    return 1.0f - expf(-TWO_PI * hz / (float)MADE_WAVE_RATE);
}

typedef struct voice {
    float phase;
    float bright;     /* noise under about 4600 Hz */
    float middle;     /* under about 2100 */
    float dull;       /* under about 700 */
    float low;        /* under about 260 */
    float grain;
} voice_t;

static float now(const part_t *part, float t, float size)
{
    return part->level * expf(-t / (part->life * size));
}

static float next_sample(const mix_t *mix, voice_t *v, uint32_t *random, float t, float size)
{
    const float step = 1.0f / (float)MADE_WAVE_RATE;
    float       noise = 2.0f * random_unit(random) - 1.0f;

    v->bright += pole(4600.0f / size) * (noise - v->bright);
    v->middle += pole(2100.0f / size) * (noise - v->middle);
    v->dull   += pole(700.0f / size) * (noise - v->dull);
    v->low    += pole(260.0f / size) * (noise - v->low);
    v->phase  += TWO_PI * step * (THUMP_LOW + THUMP_DROP * expf(-t / 0.03f)) / size;
    v->grain  *= expf(-step / GRAIN_LIFE);
    if (random_unit(random) < GRAINS * step * expf(-t / (mix->crunch.life * size))) {
        v->grain = 0.35f + 0.65f * random_unit(random);
    }
    return sinf(v->phase) * now(&mix->thump, t, size) +
           (v->middle - v->low) * now(&mix->rush, t, size) +
           (v->bright - v->dull) * v->grain * now(&mix->crunch, t, size) +
           (v->bright - v->low) * now(&mix->powder, t, size);
}

/* One pass to find the loudest sample and one to write: the sound is made twice, so nothing has
 * to be kept in between. */
static float run(const mix_t *mix, uint32_t seed, float size, int16_t *out, uint32_t count,
                 float gain)
{
    voice_t  v;
    uint32_t random = (seed * 2654435761u) | 1u;
    float    loudest = 0.0f;
    uint32_t i;

    memset(&v, 0, sizeof v);
    for (i = 0; i < count; ++i) {
        float t = (float)i / (float)MADE_WAVE_RATE;
        float left = (float)(count - 1u - i) / (float)MADE_WAVE_RATE;
        float s = next_sample(mix, &v, &random, t, size) * fminf(t / ATTACK, 1.0f) *
                  fminf(left / FADE_OUT, 1.0f);

        loudest = fmaxf(loudest, fabsf(s));
        if (out != NULL) {
            /* `gain` takes the loudest sample to 1, so this reaches the peak and no further. */
            out[i] = (int16_t)(mix->peak * tanhf(mix->drive * s * gain) /
                               tanhf(mix->drive));
        }
    }
    return loudest;
}

static uint32_t render(const mix_t *mix, uint32_t seed, float size, int16_t *out, uint32_t room)
{
    uint32_t count;
    float    loudest;

    size  = numeric_clamp(size, 0.5f, 2.0f);
    count = (uint32_t)(mix->seconds * size * (float)MADE_WAVE_RATE);
    if (count > room) {
        count = room;
    }
    if (count == 0u) {
        return 0u;
    }
    loudest = run(mix, seed, size, NULL, count, 0.0f);
    (void)run(mix, seed, size, out, count, (loudest > 0.0f) ? 1.0f / loudest : 0.0f);
    return count;
}

uint32_t ball_sound_render(uint32_t seed, float size, int16_t *out, uint32_t room)
{
    return render(&BURST, seed, size, out, room);
}

uint32_t ball_sound_thud(uint32_t seed, int16_t *out, uint32_t room)
{
    return render(&THUD, seed, 1.0f, out, room);
}
