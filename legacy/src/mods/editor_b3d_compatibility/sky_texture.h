/* sky_texture.h: a picture of our own inside the engine's own texture cache, and the pass that
 * draws with it.
 *
 * The engine has one texture creation path and everything in the game goes through it: a source
 * buffer in, a cache record out, a system surface filled a row at a time and a managed surface
 * loaded from it. Taking that path, and not making Direct3D surfaces by hand, keeps this
 * feature out of the graphics layer's way: whatever translation the player's install runs under,
 * every texture the game already draws was created by these same calls, so a sky made this way
 * is created the same way as the wall beside it.
 *
 * Two things it asks of a source picture:
 *
 *   Sixteen bits a texel, in the device's own layout. A palettised source would be converted for
 *   us, but a palette of 256 colours is the one thing a sky cannot afford, and index 0 is the
 *   engine's colour key besides. So the pixels are packed here, through the shifts in the format
 *   record the device chose, and no guess is made about whether that is 565 or 555.
 *
 *   A size the engine will accept. It clamps a texture to 256 on each axis and crops what is
 *   past that; it does not scale. large_textures raises the clamp when it is installed;
 *   nothing here asks it to, and nothing here depends on it. A face bigger than the clamp is
 *   cropped by the engine, so the size the picture is authored at is the player's own choice
 *   and the log says what was uploaded.
 *
 * Internal to editor_b3d_compatibility.
 */
#ifndef EDITOR_B3D_COMPATIBILITY_SKY_TEXTURE_H
#define EDITOR_B3D_COMPATIBILITY_SKY_TEXTURE_H

#include "sky_camera.h"
#include "sky_cube.h"

#include <stdbool.h>
#include <stdint.h>

/* Resolves the engine's texture calls and the format the device chose. False when any refuses,
 * with the reason in the log; the sky is then drawn in its colours alone. */
bool sky_texture_resolve(void);

/* True once the calls stand. Nothing else decides whether a picture is worth loading. */
bool sky_texture_available(void);

/* Uploads one picture: `pixels` is `width` by `height` in 32-bit ARGB, packed here into the
 * device's own sixteen bits. Answers what to hand sky_cube_set_texture(), or NULL with the
 * reason in the log. */
sky_cube_texture_t sky_texture_upload(const uint32_t *pixels, uint32_t width, uint32_t height,
                                      const char *name);

/* Draws one already cut and turned quad: projects its corners, binds `texture` (or no texture
 * when it is NULL) and hands the fan to the engine. */
bool sky_texture_draw(const sky_view_t *view, const sky_corner_t *corners, uint32_t count,
                      sky_cube_texture_t texture);

/* Whether the engine still holds `texture` on the device. It lets go of every picture at once when
 * the device closes, a change of resolution or of window mode, and a face whose picture is gone is
 * drawn plain white; a caller that keeps the pixels uploads them again. */
bool sky_texture_is_loaded(sky_cube_texture_t texture);

/* Gives a picture back: the engine drops it from its cache, then the record is freed. When the
 * engine's drop did not resolve the record is kept instead, since freeing memory the engine may
 * still walk is worse than keeping it. NULL does nothing. */
void sky_texture_release(sky_cube_texture_t texture);

/* Puts the engine's own texture binding back, once, after the pass. Without it the level's next
 * face would be drawn with whatever the sky left bound. */
void sky_texture_release_binding(void);

#endif /* EDITOR_B3D_COMPATIBILITY_SKY_TEXTURE_H */
