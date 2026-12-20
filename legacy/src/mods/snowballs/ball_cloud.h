/* ball_cloud.h: the bursts of snow in the air, stepped and drawn once a frame.
 *
 * Drawn from the head of render_frameEnd (common/frame_hook.h), after the world and everything
 * see-through in it and before the HUD, with the camera the frame's objects were drawn with. A
 * menu frame draws no objects and gets no bursts. The step is common/level_clock.h's, so a burst
 * stands still in the pause.
 */
#ifndef SNOWBALLS_BALL_CLOUD_H
#define SNOWBALLS_BALL_CLOUD_H

#include <stdbool.h>

/* Places the per frame callback. False when it or the pause flags could not be found; there are
 * then no bursts. */
bool ball_cloud_install(void);

/* An object was drawn: the first call of a frame keeps its camera for the bursts. */
void ball_cloud_note_world(void);

/* A snowball went off here. */
void ball_cloud_start(const float at[3], float size);

#endif /* SNOWBALLS_BALL_CLOUD_H */
