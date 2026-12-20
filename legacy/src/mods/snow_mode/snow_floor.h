/* snow_floor.h: snow lying on the floors.
 *
 * bapvrt_submitWorld draws every opaque world face there and then, one call to drawNGon a face,
 * at 0x0041B99D. That call is redirected here. The engine's draw goes first and is untouched;
 * a face that faces upwards is then copied into a list with its texture taken away and its
 * colour turned white, and the list is drawn over the world at exactly the depth the faces were
 * drawn at, with the depth test relaxed to let an equal depth through, the rule the engine's own
 * decals pass by. Everything drawn later, decals, models, see-through faces and the HUD, lands on
 * top of it.
 */
#ifndef SNOW_MODE_SNOW_FLOOR_H
#define SNOW_MODE_SNOW_FLOOR_H

#include "snow_mode.h"
#include "snow_sites.h"

#include <stdbool.h>

/* Remembers the engine's locations and answers where the face call is to go. */
const void *snow_floor_prepare(const snow_engine_t *engine);

/* The face call has been redirected; from now on a live frame collects faces. */
void snow_floor_activate(void);

/* Around the engine's world submission in a live frame: the first opens the lists for this
 * frame, the second draws what they hold. `world` is the submission's first argument. */
void snow_floor_begin(const void *world, const snow_frame_t *frame);
void snow_floor_end(void);

/* The next frame that lays snow says so in the log again. */
void snow_floor_reset_report(void);

#endif /* SNOW_MODE_SNOW_FLOOR_H */
