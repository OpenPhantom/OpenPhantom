/* ball_hud.h: the weapon picture on the status bar is a snowball while a grenade is in the hand.
 *
 * status_drawHud draws the picture with one call to texture_drawSprite, and that call is
 * redirected to mark that it is running. texture_drawSprite ends in one call to the polygon
 * draw, redirected as well: while the mark stands, the ball is drawn there in the rectangle the
 * sprite was about to fill. The rectangle is taken at that last step because other DLLs resize it
 * on the way. The ammunition count is written over the ball by the engine afterwards.
 */
#ifndef SNOWBALLS_BALL_HUD_H
#define SNOWBALLS_BALL_HUD_H

#include "ball_sites.h"

#include <stdbool.h>

/* Places the two redirects. False when one could not be placed; the picture is then the game's. */
bool ball_hud_install(const ball_sites_t *sites);

#endif /* SNOWBALLS_BALL_HUD_H */
