/* play_frame.h: the call at the head of the engine's frame that the quick load stands in.
 *
 * sys_frame begins by waiting for the next frame. A quick load that was asked for is done straight
 * after that wait, between two frames. The engine's own two flags for a level that is paused or not
 * running are found there as well.
 */
#ifndef DEV_OVERLAY_PLAY_FRAME_H
#define DEV_OVERLAY_PLAY_FRAME_H

#include <stdbool.h>

/* Resolves the frame and redirects its first call. */
void play_frame_install(void);

bool play_frame_is_available(void);

/* Whether a level is running and nothing has paused it: the engine's own two flags. */
bool play_frame_game_runs(void);

/* Raises or lowers the engine's own pause, for a load, which its menu makes with it raised. */
void play_frame_set_paused(bool paused);

#endif /* DEV_OVERLAY_PLAY_FRAME_H */
