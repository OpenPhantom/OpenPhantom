/* snowballs.h: thrown grenades look like snowballs and burst into snow.
 *
 * The thermal detonator, the grenade and the Gungan energy ball are snowballs wherever they are
 * seen: lying in a level, in the hand, on the status bar and in flight. Where one goes off, a cloud
 * of snow and the sound of it take the place of the fire, the fireball, the lightning, the scorch
 * mark, the orange light and the bang, and a detonator bounces with a soft thud. Only what is seen
 * and heard changes: the throw, the bounce, the fuse and the damage are the game's own.
 *
 * One switch, [snowballs] Snowballs, off unless the settings file says 1, read again about once a
 * second so the developer menu's row takes effect while the game runs. It is this machine's own
 * picture: in a multiplayer session a player with it on sees everybody's grenades as snowballs,
 * and a player with it off sees grenades. With the switch off every hook this DLL places only
 * forwards to the engine.
 *
 *   ball_sites.c   where the engine's shot and effect routines are
 *   ball_shape.c   the ball's mesh
 *   ball_models.c  which models show a grenade, and where on them
 *   ball_draw.c    the detour on fx_thingDraw and the ball drawn over the grenade
 *   ball_icon.c    the picture on the status bar
 *   ball_hud.c     the two redirects that put it there
 *   ball_impact.c  the detours that keep the fire away while a snowball goes off
 *   ball_sound.c   the sounds of it, made up from nothing
 *   ball_voice.c   those sounds handed to the engine to play
 *   ball_burst.c   the cloud of snow's arithmetic
 *   ball_cloud.c   the clouds in the air, stepped and drawn once a frame
 */
#ifndef SNOWBALLS_SNOWBALLS_H
#define SNOWBALLS_SNOWBALLS_H

#include <stdbool.h>

#define SNOWBALLS_SECTION "snowballs"

void snowballs_install(void);

/* Grenades are snowballs now: switched on and installed. */
bool snowballs_live(void);

/* Reads the switch again when a second has passed since the last read. Cheap to call per drawn
 * object. */
void snowballs_poll(void);

#endif /* SNOWBALLS_SNOWBALLS_H */
