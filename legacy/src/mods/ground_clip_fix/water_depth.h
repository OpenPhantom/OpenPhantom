/* water_depth.h: when the water over a floor is too shallow to swim in, with no engine in it. */
#ifndef GROUND_CLIP_FIX_WATER_DEPTH_H
#define GROUND_CLIP_FIX_WATER_DEPTH_H

/* How far under the surface the engine holds a swimmer's feet. */
#define WATER_FEET_BELOW 0.72f

/* Water no deeper than this over the floor puts the swimmer on it. The engine's own limit for
 * entering the water is half a unit; this sits well under it, so a shelf or a slope somebody swims
 * over today is swum over as before. */
#define WATER_ANKLE_DEEP 0.22f

/* The surface height to answer a swimmer with. Both heights are measured from the feet, upwards.
 *
 * That is `surface` itself while there is water to swim in, and otherwise the one that has the
 * engine put the feet on the floor, where its own depth test ends the swim. A height the engine
 * uses for "none here" is passed on as it came, whichever of the two it is. */
float water_depth_surface(float surface, float floor);

#endif /* GROUND_CLIP_FIX_WATER_DEPTH_H */
