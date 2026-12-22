/* sky_procedural_styles.h: the numbers behind each sky style sky_procedural.c paints.
 *
 * A style is a gradient, up to two bodies in it (a sun, a moon, a planet, or only the glow of a sun
 * hidden behind cloud), a cloud layer and a star field. Every colour is 0x00RRGGBB. The variation
 * number picks where the bodies stand inside the ranges given here, so a range is the style's own
 * promise of what it looks like, and the variation only moves things within it.
 *
 * Internal to editor_b3d_compatibility.
 */
#ifndef EDITOR_B3D_COMPATIBILITY_SKY_PROCEDURAL_STYLES_H
#define EDITOR_B3D_COMPATIBILITY_SKY_PROCEDURAL_STYLES_H

#include <stdint.h>

#define SKY_STYLE_BODIES 2u

typedef enum sky_body_kind {
    SKY_BODY_NONE = 0,
    SKY_BODY_SUN,       /* a flat bright disc with a glow round it */
    SKY_BODY_GLOW,      /* a sun behind cloud: the glow alone, no disc */
    SKY_BODY_MOON,      /* a shaded, cratered disc */
    SKY_BODY_PLANET     /* a shaded disc with bands and a lit rim */
} sky_body_kind_t;

typedef struct sky_body {
    sky_body_kind_t kind;
    uint32_t colour;             /* the disc itself */
    uint32_t accent;             /* a planet's second band colour; unused otherwise */
    uint32_t glow;               /* the light it spreads into the sky and onto the clouds */
    float    radius_deg;         /* angular radius of the disc */
    float    elevation_min_deg;  /* the variation picks the elevation between these two */
    float    elevation_max_deg;
    float    azimuth_offset_deg; /* from the azimuth the variation picks, so two bodies keep
                                    their places relative to each other */
    float    glow_strength;
    float    glow_width_deg;     /* how far from the disc the glow falls to a third */
    float    light_deg;          /* where a moon or planet is lit from: 0 is from the front,
                                    90 from its right hand side */
} sky_body_t;

typedef struct sky_style {
    const char *name;
    uint32_t    zenith;
    uint32_t    horizon;
    float       gradient_power;  /* below 1 the zenith colour reaches down further */
    uint32_t    cloud_lit;       /* a thin cloud's colour */
    uint32_t    cloud_shade;     /* a thick cloud's underside */
    float       cloud_cover;     /* 0 is a clear sky, 1 is cloud from edge to edge */
    float       cloud_scale;     /* how many cloud shapes fit overhead; larger is smaller */
    float       cloud_softness;  /* how gradually a cloud's edge fades into the sky */
    float       cloud_sunlit;    /* how much of the bodies' glow the clouds pick up */
    float       star_density;    /* the share of star cells that hold a star, 0 for none */
    float       star_brightness;
    sky_body_t  body[SKY_STYLE_BODIES];
} sky_style_t;

/* How many styles the table holds. */
uint32_t sky_procedural_style_table_count(void);

/* The style numbered `style`, counting from 1, or NULL for a number that is not one. */
const sky_style_t *sky_procedural_style_entry(uint32_t style);

#endif /* EDITOR_B3D_COMPATIBILITY_SKY_PROCEDURAL_STYLES_H */
