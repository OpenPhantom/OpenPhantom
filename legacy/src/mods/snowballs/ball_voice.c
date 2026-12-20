/* ball_voice.c: see ball_voice.h. */
#include "ball_voice.h"

#include "ball_sound.h"

#include "common/logging.h"
#include "common/made_wave.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Three of each, taken in turn, so that two in a row are not the same. */
#define TURNS  3u
#define WAVES  (TURNS * (uint32_t)BALL_VOICES)

#define LARGE  1.35f

/* Whole WAV files in memory, as the engine holds its own. They stay for as long as the process
 * does, because a channel can be playing one at any time. */
typedef struct wave {
    uint8_t header[MADE_WAVE_HEADER];
    int16_t samples[BALL_SOUND_SAMPLES_MOST];
} wave_t;
_Static_assert(sizeof(wave_t) == MADE_WAVE_HEADER + BALL_SOUND_SAMPLES_MOST * 2u,
               "the samples follow the header without a gap");

static const char *const NAMES[WAVES] = {
    "openphantom_snow1.wav", "openphantom_snow2.wav", "openphantom_snow3.wav",
    "openphantom_snow4.wav", "openphantom_snow5.wav", "openphantom_snow6.wav",
    "openphantom_snow7.wav", "openphantom_snow8.wav", "openphantom_snow9.wav"
};

static struct {
    play_by_name_fn_t play;
    uint32_t          turn;
    bool              made[WAVES];
    bool              warned;
    wave_t            wave[WAVES];
} voice;

void ball_voice_install(const ball_sites_t *sites)
{
    voice.play = (play_by_name_fn_t)sites->play_by_name;
}

static void make(uint32_t i)
{
    if (!voice.made[i]) {
        int16_t *out = voice.wave[i].samples;
        uint32_t which = i / TURNS;
        uint32_t samples =
            (which == (uint32_t)BALL_VOICE_BOUNCE)
                ? ball_sound_thud(i + 1u, out, BALL_SOUND_SAMPLES_MOST)
                : ball_sound_render(i + 1u,
                                    (which == (uint32_t)BALL_VOICE_BURST_LARGE) ? LARGE : 1.0f,
                                    out, BALL_SOUND_SAMPLES_MOST);

        made_wave_header(voice.wave[i].header, samples);
        voice.made[i] = true;
    }
}

int32_t ball_voice_play(int32_t cue, const char *name, int32_t *handle, const float *at,
                        uint32_t flags, ball_voice_t which)
{
    uint32_t i = (uint32_t)which * TURNS + voice.turn % TURNS;

    ++voice.turn;
    make(i);
    if (!made_wave_hold(NAMES[i], &voice.wave[i])) {
        if (!voice.warned) {
            voice.warned = true;
            log_warning("the engine has no sound record to give, so a snowball sounds like a "
                        "grenade");
        }
        return voice.play(cue, name, handle, at, flags);
    }
    return voice.play(cue, NAMES[i], handle, at, flags);
}
