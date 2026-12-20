/* ball_sound.h: the sounds of a snowball bursting and of one bouncing, made up from nothing, with
 * no engine in it.
 *
 * A burst is four things on top of each other: a low thump, a soft rush of noise as the ball gives
 * way, a crunch of many tiny grains, and powder settling. No recording and nothing of the game's is
 * in it. The same seed always makes the same sound.
 */
#ifndef SNOWBALLS_BALL_SOUND_H
#define SNOWBALLS_BALL_SOUND_H

#include <stdint.h>

#define BALL_SOUND_SAMPLES_MOST 22050u     /* a second, at MADE_WAVE_RATE */

/* Writes at most `room` samples and answers how many: 0.65 seconds at a size of 1, longer and
 * deeper above it. It starts and ends in silence. */
uint32_t ball_sound_render(uint32_t seed, float size, int16_t *out, uint32_t room);

/* The soft thud of a snowball that lands and bounces on, 0.22 seconds and quieter. */
uint32_t ball_sound_thud(uint32_t seed, int16_t *out, uint32_t room);

#endif /* SNOWBALLS_BALL_SOUND_H */
