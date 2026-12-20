/* sleigh_bells.c: see sleigh_bells.h. */
#include "sleigh_bells.h"

#include "common/bell_sound.h"
#include "common/made_wave.h"

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* They ring this far apart, in units travelled, and no oftener than this many seconds. */
#define BELLS_APART      4.5f
#define BELLS_SOONEST    0.55f
#define SLOWEST          0.5f
#define BELLS            3u

typedef struct wave {
    uint8_t header[MADE_WAVE_HEADER];
    int16_t samples[BELL_SAMPLES_MOST];
} wave_t;
_Static_assert(sizeof(wave_t) == MADE_WAVE_HEADER + BELL_SAMPLES_MOST * 2u,
               "the samples follow the header without a gap");

static const char *const NAMES[BELLS] = { "openphantom_sleigh1.wav", "openphantom_sleigh2.wav",
                                          "openphantom_sleigh3.wav" };

static struct {
    bool     works;
    float    travelled;          /* since the last shake */
    float    waited;
    uint32_t turn;
    bool     made[BELLS];
    wave_t   wave[BELLS];
} bells;

void sleigh_bells_resolve(void)
{
    bells.works = made_wave_resolve() && made_wave_play_resolve();
}

void sleigh_bells_ring(const float at[3])
{
    uint32_t i = bells.turn++ % BELLS;

    bells.travelled = 0.0f;
    bells.waited = 0.0f;
    if (!bells.works) {
        return;
    }
    if (!bells.made[i]) {
        uint32_t samples = bell_sound_render(BELL_SWING, i + 11u, bells.wave[i].samples,
                                             BELL_SAMPLES_MOST);

        made_wave_header(bells.wave[i].header, samples);
        bells.made[i] = true;
    }
    if (made_wave_hold(NAMES[i], &bells.wave[i])) {
        made_wave_play(NAMES[i], at);
    }
}

void sleigh_bells_along(const float at[3], float speed, float step)
{
    if (!(step > 0.0f)) {
        return;
    }
    bells.travelled += fabsf(speed) * step;
    bells.waited += step;
    if (fabsf(speed) >= SLOWEST && bells.travelled >= BELLS_APART &&
        bells.waited >= BELLS_SOONEST) {
        sleigh_bells_ring(at);
    }
}
