/* sky_fog.h: the level's fog colour, for a sky made to meet it.
 *
 * The engine clears the picture to its fog colour and fades distant geometry into the same colour,
 * so the colour is what a level's far end looks like. A sky made by sky_procedural.c meets it at
 * the horizon, or every distant wall would stand out against the sky as a fog-coloured shape.
 *
 * The colour is asked of the engine's own getter, three cells written out through three optional
 * pointers, the same call the game's effects make to save the fog before a flash and put it back
 * afterwards. It is read when a sky is made, not every frame: an effect that tints the fog for a
 * moment should not be baked into the sky.
 *
 * Internal to editor_b3d_compatibility.
 */
#ifndef EDITOR_B3D_COMPATIBILITY_SKY_FOG_H
#define EDITOR_B3D_COMPATIBILITY_SKY_FOG_H

#include <stdbool.h>
#include <stdint.h>

/* Resolves the getter. False when its pattern does not match once, with the reason in the log; a
 * sky is then made without knowing the fog. Writes nothing into the engine. */
bool sky_fog_resolve(void);

/* The fog colour the engine holds now, 0x00RRGGBB. False before sky_fog_resolve() succeeded. */
bool sky_fog_colour(uint32_t *out_rgb);

#endif /* EDITOR_B3D_COMPATIBILITY_SKY_FOG_H */
