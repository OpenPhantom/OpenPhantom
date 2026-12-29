/* sinking_water.h: water that is let out of a pool must not take the swimmer through its floor.
 *
 * The swim tick at 0x0044D2CB puts the player's feet 0.72 under the surface on every step and then
 * asks whether the water is still half a unit deep there. It measures from the feet it has just
 * placed, so the answer is always 0.72 and the swim never ends for want of water. Where a level
 * lowers its water to below the pool's floor, the player goes down with it. The floor probe looks
 * no further than one unit above the feet, so a little later there is no floor at all, the swim
 * turns into a fall, and the fall kills.
 *
 * So the one call that asks for the surface is answered here. While there is water to swim in the
 * engine's own answer goes back untouched. Once what is left over the floor is ankle deep, the
 * answer is the height that puts the feet on that floor, and the engine's own test ends the swim.
 */
#ifndef GROUND_CLIP_FIX_SINKING_WATER_H
#define GROUND_CLIP_FIX_SINKING_WATER_H

#include <stdbool.h>

/* False, said in the log, when the site did not resolve; the rest of this module stands without
 * it. */
bool sinking_water_install(void);

#endif /* GROUND_CLIP_FIX_SINKING_WATER_H */
