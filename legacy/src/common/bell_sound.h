/* bell_sound.h: the sleigh bells, made up from nothing, with no engine in it.
 *
 * A shake is a handful of small bells struck within a few thousandths of a second of each other,
 * and a small bell is five tones that do not fit together and die away, the highest first. The same
 * number always makes the same sound.
 */
#ifndef COMMON_BELL_SOUND_H
#define COMMON_BELL_SOUND_H

#include <stdint.h>

#define BELL_SAMPLES_MOST 22050u     /* a second, at MADE_WAVE_RATE */

typedef enum bell_sound {
    BELL_SWING,          /* three quick soft shakes, 0.45 seconds */
    BELL_PICKUP,         /* two louder ones, the second higher, 0.8 seconds */
    BELL_SOUNDS
} bell_sound_t;

/* Writes at most `room` samples and answers how many. It starts and ends in silence. */
uint32_t bell_sound_render(bell_sound_t which, uint32_t seed, int16_t *out, uint32_t room);

#endif /* COMMON_BELL_SOUND_H */
