/* level_loop.h: a background sound placed in a level runs without a break. */
#ifndef SOUND_LIFETIME_FIX_LEVEL_LOOP_H
#define SOUND_LIFETIME_FIX_LEVEL_LOOP_H

/* Reads its own key, [sound_lifetime_fix] LoopLevelSounds, and stays off with a line in the log
 * when the engine's level sound walk cannot be found. */
void level_loop_install(void);

#endif
