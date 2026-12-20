/* candy_canes.h: lightsabers are candy canes.
 *
 * Every lightsaber blade, the player's, a companion's, Maul's two and a far player's, is drawn as a
 * white stick with red stripes winding round it and a hook at its end. Only the blade changes: the
 * hilt, the swing, the reach, the sounds and what a hit does are the game's own.
 *
 * One switch, [candy_canes] CandyCanes, off unless the settings file says 1, read again with the
 * four keys of the look about once a second so the developer menu's rows take effect while the game
 * runs. It is this machine's own picture, in a multiplayer session too. With the switch off every
 * hook this DLL places only forwards to the engine.
 *
 *   cane_sites.c   where the engine draws a blade's glow and puts its light
 *   cane_shape.c   the cane's triangles
 *   cane_colour.c  its colours
 *   cane_draw.c    the detour on rdMesh_draw and the cane drawn in place of the blade
 *   cane_glow.c    the glow and the light on the floor
 */
#ifndef CANDY_CANES_CANDY_CANES_H
#define CANDY_CANES_CANDY_CANES_H

#include <stdbool.h>

#define CANDY_CANES_SECTION "candy_canes"

/* Resolves the locations, places the hooks and reads the settings. */
void candy_canes_install(void);

/* The switch is on and the hooks stand. */
bool candy_canes_live(void);

/* Reads the settings again when the last look is about a second old. */
void candy_canes_poll(void);

#endif /* CANDY_CANES_CANDY_CANES_H */
