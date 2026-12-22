/* sky_procedural.h: a sky made here, from a handful of numbers, for the developer panel's Sky row.
 *
 * A level carries its own sky when its author painted one (sky_data.h). This is the other source:
 * six faces worked out from a style, a variation number and the level's own fog colour, so a
 * player can stand in any level and try a sky on it. Nothing here touches the engine; the faces
 * come out in the same shape sky_data_read() gives, and everything after that is shared.
 *
 * Every texel is the colour of one direction. The direction is sky_cube_direction()'s own for the
 * texel's place on its face, and that place is x / (side - 1), not the texel's middle: the pass
 * pulls each face's corners in by half a texel (sky_cube_inset_uv), so the outermost texel is drawn
 * exactly on the cube's edge. Two faces that share an edge therefore work out their edge texels for
 * one and the same direction, and the seam is not there to see.
 *
 * The horizon is where the fog matters. The engine fades the level's geometry into its fog colour
 * as it recedes, and until now the cleared background was that same colour. A sky whose horizon is
 * some other colour shows every distant wall as a fog-coloured shape against it, so when the fog
 * colour is known the sky meets it at the horizon and below, and becomes its own colours above.
 * Where it meets the fog is the player's choice, from eye level to straight down (sky_reach.h),
 * because the camera mostly looks down and sees little of a sky that stops at eye level.
 *
 * Internal to editor_b3d_compatibility, and built into the developer panel's test as well, which
 * checks that the panel lists the same styles under the same names.
 */
#ifndef EDITOR_B3D_COMPATIBILITY_SKY_PROCEDURAL_H
#define EDITOR_B3D_COMPATIBILITY_SKY_PROCEDURAL_H

#include "sky_data.h"

#include <stdbool.h>
#include <stdint.h>

/* The styles, in the order the panel lists them. 0 is not a style: it is the panel's "Level's own",
 * and asks for nothing to be made. */
#define SKY_PROCEDURAL_NONE 0u

/* The variation numbers the panel offers, inclusive. A number outside is brought into the range. */
#define SKY_PROCEDURAL_VARIATION_MIN 1u
#define SKY_PROCEDURAL_VARIATION_MAX 100u

/* The side of every face made here. The engine clamps a texture to 256 on each axis and crops past
 * it, so this is the largest that reaches the screen whole. */
#define SKY_PROCEDURAL_SIDE 256u

typedef struct sky_procedural_request {
    uint32_t style;       /* 1 to sky_procedural_style_count() */
    uint32_t variation;   /* where the clouds, the stars and the sun fall; the same number is the
                             same sky every time */
    bool     fog_known;
    uint32_t fog_rgb;     /* 0x00RRGGBB, the level's own fog colour, when fog_known */
    uint32_t reach_deg;   /* how far below eye level the sky comes down, 0 to SKY_REACH_MAX_DEG;
                             0 keeps its horizon at eye level */
} sky_procedural_request_t;

/* How many styles there are, not counting SKY_PROCEDURAL_NONE. */
uint32_t sky_procedural_style_count(void);

/* The name the panel shows for a style, at most 22 characters, or NULL for a number that is not a
 * style (SKY_PROCEDURAL_NONE included). */
const char *sky_procedural_style_name(uint32_t style);

/* Makes all six faces at SKY_PROCEDURAL_SIDE into `out`, which is cleared first and freed with
 * sky_data_free(). False, with `out` empty, for a style that does not exist or when memory runs
 * out. The same request always gives the same pixels. */
bool sky_procedural_build(const sky_procedural_request_t *request, sky_data_t *out);

/* The colour of one direction, for the tests and for anyone checking a single texel. `direction`
 * need not be of unit length. Packed 0xFFRRGGBB. The dither is not applied here: it belongs to a
 * texel's place in its picture, not to a direction. */
uint32_t sky_procedural_colour(const sky_procedural_request_t *request, const float *direction);

#endif /* EDITOR_B3D_COMPATIBILITY_SKY_PROCEDURAL_H */
