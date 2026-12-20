/* hat_frame.c: see hat_frame.h. */
#include "hat_frame.h"

/* The colours before the light: a Santa red and a warm white. */
static const float RED[3]   = { 196.0f, 24.0f, 28.0f };
static const float WHITE[3] = { 242.0f, 242.0f, 242.0f };

uint32_t hat_shade(bool white, const float light[3], float facing, float tone)
{
    return model_shade(white ? WHITE : RED, light, facing, tone);
}
