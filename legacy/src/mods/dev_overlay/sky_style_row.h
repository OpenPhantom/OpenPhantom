/* sky_style_row.h: the Sky group's three settings, the sky to draw, its variation and how far
 * down it comes.
 *
 * All three are keys of [editor_b3d_compatibility]: Sky, 0 for the level's own and 1 to 8 for a
 * style made there, SkyVariation, 1 to 100, which moves the clouds, the stars and the sun about,
 * and SkyReach, 0 to 90, the degrees below eye level the sky comes down before the fog takes over.
 * The rows write the file and never call that DLL, which reads the keys about once a second, so
 * either DLL can be deleted from mods without breaking the other.
 *
 * The style names are a copy of that DLL's own list (sky_procedural_style_name), kept here because
 * the two DLLs share nothing at run time. A unit test links both and holds them together.
 */
#ifndef DEV_OVERLAY_SKY_STYLE_ROW_H
#define DEV_OVERLAY_SKY_STYLE_ROW_H

#include <stdbool.h>
#include <stdint.h>

/* Sky=0: the game as it shipped, or the sky an edited level carries. */
#define SKY_STYLE_LEVELS_OWN 0
/* The styles after it, numbered from 1. */
#define SKY_STYLE_COUNT      8
/* The entries of the list: the level's own and every style. */
#define SKY_STYLE_ENTRIES    (SKY_STYLE_COUNT + 1)

#define SKY_VARIATION_LEAST    1.0f
#define SKY_VARIATION_MOST     100.0f
#define SKY_VARIATION_STANDARD 1.0f

/* 0 meets the fog at eye level; 90 goes all the way round, as the editor's skies do. */
#define SKY_REACH_LEAST    0.0f
#define SKY_REACH_MOST     90.0f
#define SKY_REACH_STANDARD 90.0f

/* The name of entry `style`, 0 to SKY_STYLE_COUNT, or NULL past the end. */
const char *sky_style_row_name(int32_t style);

/* The chosen entry, read from the file and brought into 0 to SKY_STYLE_COUNT; a number outside
 * reads as the level's own, which is what the sky DLL does with it as well. */
int32_t sky_style_row_get(void);

/* Writes Sky. False for an entry that does not exist or a write that did not land. */
bool sky_style_row_set(int32_t style);

/* SkyVariation as a number row: always a number to show, clamped to 1 to 100. */
bool sky_variation_row_get(float *out);

/* Rounded to a whole number and clamped, then written. */
bool sky_variation_row_set(float value);

/* SkyReach, the same way: always a number to show, clamped to 0 to 90, written whole. */
bool sky_reach_row_get(float *out);
bool sky_reach_row_set(float value);

/* Whether editor_b3d_compatibility.dll is loaded, so a choice here is seen. */
bool sky_style_row_available(void);

#endif /* DEV_OVERLAY_SKY_STYLE_ROW_H */
