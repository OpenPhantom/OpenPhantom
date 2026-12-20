/* cane_colour.c: see cane_colour.h. */
#include "cane_colour.h"

#include <stddef.h>
#include <stdint.h>

const float CANE_WHITE[3] = { 255.0f, 250.0f, 246.0f };
const float CANE_FLOOR_LIGHT[3] = { 255.0f, 70.0f, 70.0f };

static const float RED[3] = { 216.0f, 16.0f, 34.0f };
static const float GREEN[3] = { 20.0f, 156.0f, 52.0f };
static const float BLUE[3] = { 30.0f, 84.0f, 226.0f };

#define RED_CANE_GLOW 0x00FF3038u

/* Whether `name` has `part`, which is in small letters, anywhere in it. */
static bool has(const char *name, size_t size, const char *part)
{
    size_t i;

    for (i = 0; i < size && name[i] != '\0'; ++i) {
        size_t k = 0;

        while (part[k] != '\0' && i + k < size) {
            char c = name[i + k];

            if (c >= 'A' && c <= 'Z') {
                c = (char)(c - 'A' + 'a');
            }
            if (c != part[k]) {
                break;
            }
            ++k;
        }
        if (part[k] == '\0') {
            return true;
        }
    }
    return false;
}

/* The heroes' rigs are named for them: obiwan2, obinpc, lpquigon, lquinpc1. */
const float *cane_colour_stripe(const char *model, size_t size, bool own)
{
    if (own && has(model, size, "obi")) {
        return BLUE;
    }
    if (own && has(model, size, "qui")) {
        return GREEN;
    }
    return RED;
}

uint32_t cane_colour_glow(uint32_t glow, bool own)
{
    if (!own && (glow == CANE_GLOW_BLUE || glow == CANE_GLOW_GREEN || glow == CANE_GLOW_RED)) {
        return RED_CANE_GLOW;
    }
    return glow;
}
