/* bell_sound.c: the sleigh bells' samples, against the real bell_sound.c.
 *
 * Each has to be heard, never clip, begin and end in silence, ring high as a small bell does, be
 * the same every time for one number, and stay in the room it is given. */
#include "unittest.h"

#include "common/bell_sound.h"

#include "common/made_wave.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define GUARD 0x5A5A

static int16_t sound[BELL_SAMPLES_MOST + 1u];
static int16_t again[BELL_SAMPLES_MOST + 1u];

static int loudest(const int16_t *from, uint32_t count)
{
    int      most = 0;
    uint32_t i;

    for (i = 0; i < count; ++i) {
        most = (abs((int)from[i]) > most) ? abs((int)from[i]) : most;
    }
    return most;
}

/* Half the times the wave crosses the middle in a second: about its loudest tone. */
static double pitch_of(const int16_t *from, uint32_t count)
{
    uint32_t crossed = 0;
    uint32_t i;

    for (i = 1; i < count; ++i) {
        crossed += ((from[i - 1u] < 0) != (from[i] < 0)) ? 1u : 0u;
    }
    return 0.5 * (double)crossed * (double)MADE_WAVE_RATE / (double)count;
}

static void one(bell_sound_t which, uint32_t seed, int least, int most, const char *what)
{
    uint32_t count = bell_sound_render(which, seed, sound, BELL_SAMPLES_MOST);
    int      peak = loudest(sound, count);
    double   pitch = pitch_of(sound, count / 4u);

    ut_checkf(count > MADE_WAVE_RATE / 3u && count <= BELL_SAMPLES_MOST,
              "%s %u lasts between a third of a second and one", what, (unsigned)seed);
    ut_checkf(peak >= least && peak <= most, "it is as loud as it should be (%d)", peak);
    ut_check(abs((int)sound[0]) < 200 && abs((int)sound[count - 1u]) < 200,
             "it begins and ends in silence");
    ut_checkf(pitch > 1800.0 && pitch < 8000.0, "and rings high (%.0f a second)", pitch);
    ut_check(loudest(&sound[count - count / 10u], count / 10u) * 4 < peak,
             "having died away by the end");
}

static void test_the_sounds(void)
{
    uint32_t seed;

    ut_section("bells that can be played");
    for (seed = 1u; seed <= 3u; ++seed) {
        one(BELL_SWING, seed, 7000, 8100, "swing");
        one(BELL_PICKUP, seed + 3u, 12000, 13100, "pickup");
    }
}

static void test_seeds_and_room(void)
{
    uint32_t count = bell_sound_render(BELL_SWING, 1u, sound, BELL_SAMPLES_MOST);

    ut_section("numbers and room");
    ut_check(bell_sound_render(BELL_SWING, 1u, again, BELL_SAMPLES_MOST) == count &&
                 memcmp(sound, again, count * sizeof sound[0]) == 0,
             "one number makes one sound");
    (void)bell_sound_render(BELL_SWING, 2u, again, BELL_SAMPLES_MOST);
    ut_check(memcmp(sound, again, count * sizeof sound[0]) != 0, "another makes another");
    sound[100] = GUARD;
    ut_check(bell_sound_render(BELL_PICKUP, 1u, sound, 100u) == 100u && sound[100] == GUARD,
             "a short buffer is filled and not passed");
    sound[0] = GUARD;
    ut_check(bell_sound_render(BELL_PICKUP, 1u, sound, 0u) == 0u && sound[0] == GUARD,
             "no room writes nothing");
}

int main(void)
{
    test_the_sounds();
    test_seeds_and_room();
    return ut_summary("the bells");
}
