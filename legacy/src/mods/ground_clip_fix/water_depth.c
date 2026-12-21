/* water_depth.c: see water_depth.h. */
#include "water_depth.h"

/* The engine answers 3.4e38 for no surface and for no floor. Nothing real is near this. */
#define NOWHERE 1.0e30f

float water_depth_surface(float surface, float floor)
{
    if (!(surface > -NOWHERE && surface < NOWHERE) || !(floor > -NOWHERE && floor < NOWHERE) ||
        surface - floor > WATER_ANKLE_DEEP) {
        return surface;
    }
    return floor + WATER_FEET_BELOW;
}
