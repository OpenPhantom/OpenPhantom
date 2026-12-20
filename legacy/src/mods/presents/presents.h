/* presents.h: the things a player picks up are wrapped presents.
 *
 * Health, the shield and every gun that lies about to be picked up is drawn as a box in wrapping
 * paper with a ribbon and a bow, its size the size of what is inside. Only the picture changes:
 * what is inside, where it lies and what taking it does are the game's own. Grenades, detonators
 * and energy balls are left alone, since snowballs.dll has those, and so is everything a story
 * needs.
 *
 * One switch, [presents] Presents, off unless the settings file says 1, read again about once a
 * second so the developer menu's row takes effect while the game runs. It is this machine's own
 * picture, in a multiplayer session too. With the switch off the hook this DLL places only forwards
 * to the engine.
 *
 *   present_wrap.c   which models are wrapped, and in what colours
 *   present_shape.c  the box, the ribbon and the bow
 *   presents.c       the detour on rdMesh_draw, and the box drawn round the mesh
 */
#ifndef PRESENTS_PRESENTS_H
#define PRESENTS_PRESENTS_H

/* Resolves the locations, places the hook and reads the settings. */
void presents_install(void);

#endif /* PRESENTS_PRESENTS_H */
