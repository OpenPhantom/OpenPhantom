/* ball_voice.h: plays a snowball's sounds where the engine plays a grenade's.
 *
 * Each sound is made once and given to the engine under a name of its own (common/made_wave.h), so
 * the engine's own call plays it.
 */
#ifndef SNOWBALLS_BALL_VOICE_H
#define SNOWBALLS_BALL_VOICE_H

#include "ball_sites.h"

#include <stdint.h>

typedef enum ball_voice {
    BALL_VOICE_BURST,
    BALL_VOICE_BURST_LARGE,
    BALL_VOICE_BOUNCE,
    BALL_VOICES
} ball_voice_t;

void ball_voice_install(const ball_sites_t *sites);

/* The engine's call, with our sound in place of `name`. Plays `name` after all when the engine
 * has no record to give. */
int32_t ball_voice_play(int32_t cue, const char *name, int32_t *handle, const float *at,
                        uint32_t flags, ball_voice_t which);

#endif /* SNOWBALLS_BALL_VOICE_H */
