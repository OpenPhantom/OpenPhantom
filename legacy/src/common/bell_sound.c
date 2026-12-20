/* bell_sound.c: see bell_sound.h. */
#include "common/bell_sound.h"

#include "common/made_wave.h"

#include <math.h>
#include <stddef.h>

#define TWO_PI       6.2831853f
#define ATTACK       0.0015f     /* seconds, so a strike does not click */
#define FADE_OUT     0.04f
#define TONES        5u
#define BELLS        6u          /* struck in one shake */
#define SCATTER      0.022f      /* seconds they are spread over */
#define SHAKES_MOST  3u

typedef struct shake {
    float at;                    /* seconds */
    float level;
    float pitch;                 /* times the bells' own */
} shake_t;

typedef struct ring {
    float   seconds;
    float   peak;
    float   life;                /* seconds the lowest tone takes to fall to a third */
    shake_t shake[SHAKES_MOST];  /* one with a level of 0 is not there */
} ring_t;

static const ring_t RINGS[BELL_SOUNDS] = {
    { 0.45f, 8000.0f, 0.065f,
      { { 0.0f, 1.0f, 1.0f }, { 0.11f, 0.75f, 1.06f }, { 0.20f, 0.55f, 0.97f } } },
    { 0.80f, 13000.0f, 0.15f,
      { { 0.0f, 0.85f, 0.90f }, { 0.15f, 1.0f, 1.12f }, { 0.0f, 0.0f, 0.0f } } }
};

/* The tones of one small bell, times its lowest, how loud each is and how much shorter it lasts. */
static const float TONE[TONES][3] = {
    { 1.00f, 1.00f, 1.00f }, { 1.48f, 0.70f, 0.75f }, { 2.04f, 0.55f, 0.55f },
    { 2.61f, 0.35f, 0.40f }, { 3.18f, 0.22f, 0.30f }
};

/* The lowest tone of the lowest bell, and how much higher the others may be. */
#define LOWEST_HZ    2350.0f
#define SPREAD_HZ    950.0f

static float random_unit(uint32_t *state)
{
    uint32_t x = *state;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return (float)(x & 0xFFFFu) / 65535.0f;
}

/* One bell from its strike on, added to what is there. A tone the format cannot carry is left
 * out. */
static void strike(float *sum, uint32_t count, float at, float hz, float level, float life)
{
    const float step = 1.0f / (float)MADE_WAVE_RATE;
    uint32_t    first = (uint32_t)(at * (float)MADE_WAVE_RATE);
    uint32_t    tone;
    uint32_t    i;

    for (tone = 0; tone < TONES; ++tone) {
        float turn = TWO_PI * hz * TONE[tone][0] * step;
        float fall = expf(-step / (life * TONE[tone][2]));
        float loud = level * TONE[tone][1];

        if (hz * TONE[tone][0] > 0.45f * (float)MADE_WAVE_RATE) {
            continue;
        }
        for (i = first; i < count; ++i) {
            float since = (float)(i - first);

            sum[i] += sinf(turn * since) * loud * fminf(since * step / ATTACK, 1.0f);
            loud *= fall;
        }
    }
}

uint32_t bell_sound_render(bell_sound_t which, uint32_t seed, int16_t *out, uint32_t room)
{
    static float  sum[BELL_SAMPLES_MOST];
    const ring_t *ring = &RINGS[which];
    uint32_t      random = (seed * 2654435761u) | 1u;
    uint32_t      count = (uint32_t)(ring->seconds * (float)MADE_WAVE_RATE);
    float         loudest = 0.0f;
    uint32_t      shake;
    uint32_t      bell;
    uint32_t      i;

    count = (count > room) ? room : count;
    count = (count > BELL_SAMPLES_MOST) ? BELL_SAMPLES_MOST : count;
    for (i = 0; i < count; ++i) {
        sum[i] = 0.0f;
    }
    for (shake = 0; shake < SHAKES_MOST; ++shake) {
        const shake_t *s = &ring->shake[shake];

        for (bell = 0; bell < BELLS && s->level > 0.0f; ++bell) {
            float at = s->at + SCATTER * random_unit(&random);
            float hz = (LOWEST_HZ + SPREAD_HZ * random_unit(&random)) * s->pitch;

            strike(sum, count, at, hz, s->level * (0.5f + 0.5f * random_unit(&random)),
                   ring->life);
        }
    }
    for (i = 0; i < count; ++i) {
        float left = (float)(count - 1u - i) / (float)MADE_WAVE_RATE;

        sum[i] *= fminf(left / FADE_OUT, 1.0f);
        loudest = fmaxf(loudest, fabsf(sum[i]));
    }
    for (i = 0; i < count; ++i) {
        out[i] = (int16_t)((loudest > 0.0f) ? ring->peak * sum[i] / loudest : 0.0f);
    }
    return count;
}
