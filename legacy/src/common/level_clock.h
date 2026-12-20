/* level_clock.h: the step a level's own animation takes each frame, 0 while the game is paused.
 *
 * sys_frame steps the world only while neither of two flags is set (0x0043EA13: the level frozen,
 * or a menu over it). A DLL that animates something of its own in the world asks here once a
 * frame, so its picture stands still in the pause as the world does.
 */
#ifndef COMMON_LEVEL_CLOCK_H
#define COMMON_LEVEL_CLOCK_H

#include <stdbool.h>

/* A long frame moves nothing further than a tenth of a second would. */
#define LEVEL_CLOCK_LONGEST_STEP 0.1f

/* Finds the two flags. Install time only; a second call answers the first one's result. */
bool level_clock_resolve(void);

/* Reads g_frameDelta's address out of the frame hook's site, once the hook stands
 * (common/frame_hook.h). False when it was not found and the wall clock is used. */
bool level_clock_use_frame_delta(void);

/* Seconds since the last frame, 0 in the pause or when the number is not a positive one, and
 * never more than LEVEL_CLOCK_LONGEST_STEP. To be called once a frame: the wall clock measures
 * from the last call. */
float level_clock_step(void);

#endif /* COMMON_LEVEL_CLOCK_H */
