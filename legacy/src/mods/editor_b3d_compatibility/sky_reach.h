/* sky_reach.h: how far below eye level a made sky comes down before the level's fog takes over.
 *
 * The game's camera looks down at the player most of the time. A sky that meets the fog at eye
 * level, which keeps every far wall that fades into the fog from showing as a shape against it,
 * therefore shows only at the very top of the screen. The reach is the player's choice between the
 * two: the sky goes on below eye level for that many degrees, and only under that does it fade into
 * the fog. At 0 it meets the fog at eye level; at 90 it goes all the way round, as the editor's own
 * skies do.
 *
 * Below eye level the sky is its upper half seen in a mirror: the colour at some depth is the colour
 * at the same height above, so the two halves meet at eye level without a line. Suns, moons and
 * planets are not mirrored; they stay where they are, above.
 *
 * Internal to editor_b3d_compatibility.
 */
#ifndef EDITOR_B3D_COMPATIBILITY_SKY_REACH_H
#define EDITOR_B3D_COMPATIBILITY_SKY_REACH_H

#include <stdbool.h>
#include <stdint.h>

/* The furthest the sky can come down, in degrees below eye level: all the way to straight down. */
#define SKY_REACH_MAX_DEG 90u

typedef struct sky_reach {
    uint32_t degrees;    /* 0 to SKY_REACH_MAX_DEG */
    float    fog_full;   /* the height, as the sine of the elevation, at and below which it is fog */
    float    sky_full;   /* and at and above which it is all sky */
} sky_reach_t;

/* A reach of `degrees`, brought into 0 to SKY_REACH_MAX_DEG. */
sky_reach_t sky_reach_of(uint32_t degrees);

/* How much of a direction of this height (the z of a unit direction) is sky rather than fog, 0 to
 * 1. At a reach of 0 the fade runs from eye level to 12 degrees above it. */
float sky_reach_sky_share(const sky_reach_t *reach, float height);

/* The direction whose colour a direction below eye level takes: the same way round, as far up as it
 * is down. A direction at or above eye level is its own. Both may be the same array. */
void sky_reach_mirror(const float *real, float *mirrored);

/* Whether a direction is below eye level, and so reads its clouds from the mirrored side. */
bool sky_reach_is_below(const float *real);

#endif /* EDITOR_B3D_COMPATIBILITY_SKY_REACH_H */
