/* snow_flakes.h: the falling snow.
 *
 * Drawn from the head of render_frameEnd (common/frame_hook.h, the callbacks that run before the
 * engine's own), which comes after rd_flushAndPresent has drawn the sorted see-through faces and
 * before the frame end's first broadcast draws the HUD. render_frameEnd also ends menu frames,
 * which draw no world, so a frame only gets flakes when the world submission ran in it.
 */
#ifndef SNOW_MODE_SNOW_FLAKES_H
#define SNOW_MODE_SNOW_FLAKES_H

#include "snow_mode.h"

#include <stdbool.h>

/* Places the per frame callback. False when the frame hook could not be placed. */
bool snow_flakes_install(void);

/* Takes this frame's gated step: the frame delta, 0 while the level is frozen or a menu is
 * over it, and never more than a tenth of a second. Called once per live level frame, before
 * the world is drawn; the flakes then move by it and the settling clock counts it. */
float snow_flakes_frame_step(void);

/* The world was drawn this frame with this camera. */
void snow_flakes_note_world(const snow_frame_t *frame);

/* The flakes are scattered afresh on the next frame, and that frame says so in the log. */
void snow_flakes_reset(void);

#endif /* SNOW_MODE_SNOW_FLAKES_H */
