/* ball_sound.c: the sound of a burst, against the real ball_sound.c.
 *
 * It has to be loud enough to hear, never clip, begin and end in silence so it does not click,
 * die away, be the same each time for one seed, and stay inside the buffer it is given. The header
 * has to say what the samples are, because the engine believes it.
 */
#include "unittest.h"

#include "ball_sound.h"

#include "common/made_wave.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define GUARD 0x5A5A

static int16_t sound[BALL_SOUND_SAMPLES_MOST + 1u];
static int16_t again[BALL_SOUND_SAMPLES_MOST + 1u];

static int loudest(const int16_t *from, uint32_t count)
{
    int      most = 0;
    uint32_t i;

    for (i = 0; i < count; ++i) {
        int level = abs((int)from[i]);

        most = (level > most) ? level : most;
    }
    return most;
}

static double power(const int16_t *from, uint32_t count)
{
    double   sum = 0.0;
    uint32_t i;

    for (i = 0; i < count; ++i) {
        sum += (double)from[i] * (double)from[i];
    }
    return sum / (double)count;
}

static uint32_t number(const uint8_t *from, uint32_t bytes)
{
    uint32_t value = 0;
    uint32_t i;

    for (i = 0; i < bytes; ++i) {
        value |= (uint32_t)from[i] << (8u * i);
    }
    return value;
}

static void test_the_sound(void)
{
    uint32_t seed;

    ut_section("a burst that can be played");
    for (seed = 1u; seed <= 6u; ++seed) {
        float    size = (seed <= 3u) ? 1.0f : 1.35f;
        uint32_t count = ball_sound_render(seed, size, sound, BALL_SOUND_SAMPLES_MOST);
        uint32_t tenth = count / 10u;
        int      most = loudest(sound, count);

        ut_checkf(count > MADE_WAVE_RATE / 2u && count <= BALL_SOUND_SAMPLES_MOST,
                  "sound %u has %u samples, between half a second and one", (unsigned)seed,
                  (unsigned)count);
        ut_checkf(most > 20000 && most < 32767, "it is loud and does not clip (%d)", most);
        ut_check(abs((int)sound[0]) < 200 && abs((int)sound[count - 1u]) < 200,
                 "it begins and ends in silence");
        ut_check(power(sound, tenth) > 50.0 * power(&sound[count - tenth], tenth),
                 "and it has died away by the end");
    }
}

static void test_the_thud(void)
{
    uint32_t burst = ball_sound_render(1u, 1.0f, again, BALL_SOUND_SAMPLES_MOST);
    uint32_t count = ball_sound_thud(7u, sound, BALL_SOUND_SAMPLES_MOST);
    uint32_t tenth = count / 10u;

    ut_section("the thud of a bounce");
    ut_check(count > 0u && count < burst / 2u, "it is much shorter than a burst");
    ut_check(loudest(sound, count) > 12000 && loudest(sound, count) < loudest(again, burst),
             "it can be heard, and is the quieter of the two");
    ut_check(abs((int)sound[0]) < 200 && abs((int)sound[count - 1u]) < 200 &&
                 power(sound, tenth) > 50.0 * power(&sound[count - tenth], tenth),
             "it begins and ends in silence and dies away");
    sound[50] = GUARD;
    ut_check(ball_sound_thud(7u, sound, 50u) == 50u && sound[50] == GUARD,
             "and it stays in the room it is given");
}

static void test_seeds_and_sizes(void)
{
    uint32_t one = ball_sound_render(1u, 1.0f, sound, BALL_SOUND_SAMPLES_MOST);
    uint32_t same = ball_sound_render(1u, 1.0f, again, BALL_SOUND_SAMPLES_MOST);

    ut_section("seeds and sizes");
    ut_check(one == same && memcmp(sound, again, one * sizeof sound[0]) == 0,
             "one seed makes one sound");
    (void)ball_sound_render(2u, 1.0f, again, BALL_SOUND_SAMPLES_MOST);
    ut_check(memcmp(sound, again, one * sizeof sound[0]) != 0, "another seed makes another");
    ut_check(ball_sound_render(1u, 1.35f, again, BALL_SOUND_SAMPLES_MOST) > one,
             "a larger one lasts longer");
}

static void test_the_room(void)
{
    ut_section("the room it is given");
    sound[100] = GUARD;
    ut_check(ball_sound_render(1u, 1.0f, sound, 100u) == 100u && sound[100] == GUARD,
             "a short buffer is filled and not passed");
    sound[0] = GUARD;
    ut_check(ball_sound_render(1u, 1.0f, sound, 0u) == 0u && sound[0] == GUARD,
             "no room writes nothing");
    sound[BALL_SOUND_SAMPLES_MOST] = GUARD;
    ut_check(ball_sound_render(1u, 50.0f, sound, BALL_SOUND_SAMPLES_MOST) ==
                     BALL_SOUND_SAMPLES_MOST &&
                 sound[BALL_SOUND_SAMPLES_MOST] == GUARD,
             "a size out of all proportion stops at the end of the buffer");
}

static void test_the_header(void)
{
    uint8_t header[MADE_WAVE_HEADER];

    ut_section("the header");
    made_wave_header(header, 1000u);
    ut_check(memcmp(&header[0], "RIFF", 4u) == 0 && memcmp(&header[8], "WAVEfmt ", 8u) == 0 &&
                 memcmp(&header[36], "data", 4u) == 0, "the three names are in their places");
    ut_check(number(&header[4], 4u) == 2036u && number(&header[40], 4u) == 2000u,
             "both lengths count the samples' bytes");
    ut_check(number(&header[16], 4u) == 16u && number(&header[20], 2u) == 1u &&
                 number(&header[22], 2u) == 1u && number(&header[24], 4u) == 22050u &&
                 number(&header[28], 4u) == 44100u && number(&header[32], 2u) == 2u &&
                 number(&header[34], 2u) == 16u, "plain samples, one channel, 22050 a second, "
                                                 "16 bits, as the game's own explosions are");
}

int main(void)
{
    test_the_sound();
    test_the_thud();
    test_seeds_and_sizes();
    test_the_room();
    test_the_header();
    return ut_summary("the sound of a snowball");
}
