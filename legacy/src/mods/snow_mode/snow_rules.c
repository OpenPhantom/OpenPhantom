/* snow_rules.c: see snow_rules.h. */
#include "snow_rules.h"

#include "common/numeric.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

bool snow_print_ground_ready(float cover, float settle)
{
    return cover * settle >= SNOW_PRINT_LEAST_GROUND;   /* false for a NaN on either side */
}

float snow_fade_toward(float fade, float target, float seconds, float span)
{
    float move;

    target = numeric_clamp(target, 0.0f, 1.0f);
    if (!numeric_is_finite(fade) || !(span > 0.0f) || !numeric_is_finite(span)) {
        return target;
    }
    move = numeric_clamp(seconds, 0.0f, span) / span;
    if (fade < target) {
        return (fade + move > target) ? target : fade + move;
    }
    return (fade - move < target) ? target : fade - move;
}

float snow_ramp(float elapsed, float span)
{
    if (!numeric_is_finite(elapsed) || !(span > 0.0f) || !numeric_is_finite(span)) {
        return 1.0f;
    }
    return numeric_clamp(elapsed / span, 0.0f, 1.0f);
}

uint32_t snow_ramp_count(uint32_t count, float factor)
{
    float shown;

    if (!numeric_is_finite(factor)) {
        return count;
    }
    shown = ceilf(numeric_clamp(factor, 0.0f, 1.0f) * (float)count);
    return (shown >= (float)count) ? count : (uint32_t)shown;
}
