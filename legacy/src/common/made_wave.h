/* made_wave.h: lets the engine play a sound that was made in code.
 *
 * The engine plays a wave by its name, out of a record that holds the loaded file. A record that
 * already holds one is played without a file being looked for, so each of our sounds gets a record
 * under a name of its own with our samples in it, and the engine's own call then does the rest:
 * the place, the distance, the volume sliders. The engine frees a record's wave through its
 * resource list, which does not know ours and leaves it alone.
 */
#ifndef COMMON_MADE_WAVE_H
#define COMMON_MADE_WAVE_H

#include <stdbool.h>
#include <stdint.h>

/* The format of the game's own waves: 22050 a second, 16 bits, one channel. */
#define MADE_WAVE_RATE   22050u
#define MADE_WAVE_HEADER 44u

/* The WAV header in front of `samples` samples. */
void made_wave_header(uint8_t out[MADE_WAVE_HEADER], uint32_t samples);

/* Finds the engine's two routines for its sound records, once per DLL. False, with the reason
 * logged, when they did not resolve. */
bool made_wave_resolve(void);

/* Puts `wave`, a whole WAV file in memory, into the engine's record called `name`. A level that
 * ends takes the records with it, so this is asked each time a sound is about to be played. `wave`
 * has to stay for as long as the process does, because a channel can be playing it at any time.
 * False when the engine has no record to give. */
bool made_wave_hold(const char *name, const void *wave);

/* Finds the engine's routine that plays a sound by name, once per DLL. False, with the reason
 * logged, when it did not resolve. */
bool made_wave_play_resolve(void);

/* Plays the record `name` once, at the place `at` in the level or, with NULL, at the same loudness
 * everywhere. Needs made_wave_play_resolve. */
void made_wave_play(const char *name, const float *at);

#endif /* COMMON_MADE_WAVE_H */
