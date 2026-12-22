/* sky_reach.c: see sky_reach.h. */
#include "sky_reach.h"

#include <math.h>

#define DEG_TO_RAD 0.017453293f

/* How many degrees the sky takes to come out of the fog, from the reach upwards. */
#define FADE_DEG 12.0f

sky_reach_t sky_reach_of(uint32_t degrees)
{
    sky_reach_t reach;

    if (degrees > SKY_REACH_MAX_DEG) {
        degrees = SKY_REACH_MAX_DEG;
    }
    reach.degrees = degrees;
    reach.fog_full = -sinf((float)degrees * DEG_TO_RAD);
    reach.sky_full = sinf((FADE_DEG - (float)degrees) * DEG_TO_RAD);
    return reach;
}

float sky_reach_sky_share(const sky_reach_t *reach, float height)
{
    float t;

    if (height <= reach->fog_full) {
        return 0.0f;
    }
    if (height >= reach->sky_full) {
        return 1.0f;
    }
    t = (height - reach->fog_full) / (reach->sky_full - reach->fog_full);
    return t * t * (3.0f - 2.0f * t);
}

void sky_reach_mirror(const float *real, float *mirrored)
{
    mirrored[0] = real[0];
    mirrored[1] = real[1];
    mirrored[2] = fabsf(real[2]);
}

bool sky_reach_is_below(const float *real)
{
    return real[2] < 0.0f;
}
