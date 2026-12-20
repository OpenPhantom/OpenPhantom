/* hat_draw.h: the hat drawn on each character as the engine draws it.
 *
 * fx_thingDraw (0x00438E78) runs once for every object bapobj_drawAll draws, straight after the
 * model draw, and is detoured here. When the original has returned, the thing's node matrices
 * are the ones its head was just drawn with, so the hat goes to the device then and there:
 * opaque, depth tested and depth written, with the camera and projection the head's own
 * vertices went through. That puts it in the frame with the rest of the opaque world, before the
 * see-through faces and anything drawn at the frame's end (falling snow, the HUD).
 *
 * A reflection (mode 1, from bapobj_drawMirrored) gets no hat, nor a thing the engine culled,
 * nor one that is fading, dissolving, not a model, or whose head or any node above it is hidden.
 */
#ifndef SANTA_HATS_HAT_DRAW_H
#define SANTA_HATS_HAT_DRAW_H

#include <stdbool.h>

/* Places the detour. It cannot be taken out, so it is the last step of the install. False when
 * it could not be placed; nothing then stands. */
bool hat_draw_install(void);

/* The next hat drawn says so in the log, once. */
void hat_draw_reset_report(void);

#endif /* SANTA_HATS_HAT_DRAW_H */
