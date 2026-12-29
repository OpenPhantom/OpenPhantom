/* level_loop_rule.h: which sound placed in a level is meant to run without a break.
 *
 * Kept apart from the hook so the unit test can ask it without a game.
 */
#ifndef SOUND_LIFETIME_FIX_LEVEL_LOOP_RULE_H
#define SOUND_LIFETIME_FIX_LEVEL_LOOP_RULE_H

#include <stdbool.h>
#include <stdint.h>

/* The bits of a sound call's flag word this reads. */
#define SOUND_CALL_DISTANCE    0x0002u   /* fades with distance, a sound with a place */
#define SOUND_CALL_IMUSE_STATE 0x0008u
#define SOUND_CALL_LOOP        0x0010u
#define SOUND_CALL_IMUSE_SEQ   0x0400u
#define SOUND_CALL_MUSIC       (SOUND_CALL_IMUSE_STATE | SOUND_CALL_IMUSE_SEQ)

/* A call that plays a sound file and repeats it without a gap. */
static inline bool level_loop_is_looped(uint32_t flags)
{
    return (flags & SOUND_CALL_LOOP) != 0u && (flags & SOUND_CALL_MUSIC) == 0u;
}

/* True for a place that is started again the moment it ends, whose call lacks the loop bit, and
 * whose sound the same level loops somewhere else. A place with an interval, a random wait or a
 * choice of files is a sound that is meant to come and go. */
static inline bool level_loop_is_missing(uint32_t flags, float interval, float jitter,
                                         uint32_t variants, bool looped_elsewhere)
{
    return looped_elsewhere &&
           (flags & SOUND_CALL_DISTANCE) != 0u &&
           (flags & (SOUND_CALL_LOOP | SOUND_CALL_MUSIC)) == 0u &&
           interval == 0.0f && jitter == 0.0f && variants <= 1u;
}

#endif
