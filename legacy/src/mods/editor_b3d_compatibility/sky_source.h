/* sky_source.h: which sky is on the cube, and keeping it there.
 *
 * Two places a sky can come from. A level can carry its own, painted by its author (sky_data.h),
 * and the developer panel's Sky row can ask for one of the styles sky_procedural.c makes. The
 * player's choice in the panel wins over the level's own sky, because it was made on purpose and
 * can be taken back with one row; "Level's own" in the panel gives the level its say again.
 *
 * The pixels of whatever is shown are kept for as long as it is shown. The engine lets go of every
 * picture on the device when the device closes, which a change of resolution or of window mode
 * does, and a face whose picture is gone is drawn plain white; with the pixels in hand the face is
 * simply uploaded again on the next frame.
 *
 * Everything here that touches the device runs inside the world pass, on the game's own thread.
 * The level load only hands over what the level carries and asks for the cube to be made again.
 *
 * Internal to editor_b3d_compatibility.
 */
#ifndef EDITOR_B3D_COMPATIBILITY_SKY_SOURCE_H
#define EDITOR_B3D_COMPATIBILITY_SKY_SOURCE_H

#include "sky_data.h"

#include <stdbool.h>
#include <stdint.h>

/* A new level was loaded. `level_sky` is what it carries, or NULL when it carries none; on true
 * this module takes the pixels and `level_sky` is left empty. No frame is being drawn. */
void sky_source_level_loaded(sky_data_t *level_sky);

/* Once a frame, inside the world pass: reads the panel's settings about once a second, makes or
 * uploads whatever the cube should show, and answers whether there is a sky to draw. */
bool sky_source_frame(void);

/* The faces now on the cube, for the log at the end of a level: "Sunset, variation 4", "the
 * level's own", or "none". */
const char *sky_source_describe(void);

#endif /* EDITOR_B3D_COMPATIBILITY_SKY_SOURCE_H */
