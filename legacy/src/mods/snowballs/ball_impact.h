/* ball_impact.h: a snowball goes off in snow, not in fire.
 *
 * shot_ends (0x004535AF) is where every shot's end is decided, and everything an explosion looks
 * like is started inside it. It is detoured: while it runs for a grenade, the particle effects
 * started at the grenade's own position, the scorch marks round it and its orange light are
 * turned away or turned white, the fireball it leaves has its meshes hidden, the sound is a
 * snowball's (ball_voice.h), and a burst of snow is started in their place. The shot itself, the
 * area damage and the white flash of a thermal detonator run as they always did, and so does
 * whatever its victims do in answer.
 */
#ifndef SNOWBALLS_BALL_IMPACT_H
#define SNOWBALLS_BALL_IMPACT_H

#include "ball_sites.h"

#include <stdbool.h>

/* Places the four detours, shot_ends last: the other three only ever act inside it, so if one
 * cannot be placed, shot_ends is left alone and the ones that stand forward to the engine. */
bool ball_impact_install(const ball_sites_t *sites);

/* Whether all four stand, so a detonator's fireball is to go unseen. */
bool ball_impact_installed(void);

/* The next burst says so in the log, once. */
void ball_impact_reset_report(void);

#endif /* SNOWBALLS_BALL_IMPACT_H */
