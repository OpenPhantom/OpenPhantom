/* ball_draw.h: the white ball drawn over a grenade.
 *
 * fx_thingDraw is detoured (common/model_view.h). It runs straight after the engine has drawn an
 * object's model, so the ball goes to the device then and there, round the grenade's mesh that
 * was just drawn and big enough to hide all of it, opaque, depth tested and depth written, in the
 * light the engine put on it. Which objects show a grenade is ball_models.c's answer: one in
 * flight, one lying in a level, and the one in a hero's hand. A reflection shows the grenade.
 */
#ifndef SNOWBALLS_BALL_DRAW_H
#define SNOWBALLS_BALL_DRAW_H

#include <stdbool.h>

/* Places the detour. False when it could not be placed; nothing then stands. */
bool ball_draw_install(void);

/* The light on the last ball drawn in flight, 0 to 1 a channel: what a burst is lit with. */
void ball_draw_light(float light[3]);

/* The next ball drawn says so in the log, once. */
void ball_draw_reset_report(void);

#endif /* SNOWBALLS_BALL_DRAW_H */
