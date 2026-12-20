/* bolt_colour.c: see bolt_colour.h. */
#include "bolt_colour.h"

#include <string.h>

const float BOLT_PAINT[BOLT_COLOURS][3] = {
    { 255.0f, 22.0f, 28.0f }, { 16.0f, 226.0f, 52.0f }
};

/* The shots that are a flat streak. Two models have each other's name in the game's files, which
 * makes no difference here. */
static const char *const BOLT[] = {
    "shotgrn.3do", "shotred.3do", "shotdest.3do", "shotpopg.3do",
    "shotblus.3do", "shotblup.3do", "shotspin.3do", "shotyel.3do"
};

static bool same(const char *name, size_t size, const char *wanted)
{
    size_t length = strlen(wanted);

    return length < size && memcmp(name, wanted, length + 1u) == 0;
}

bool bolt_model(const char *name, size_t size)
{
    size_t i;

    for (i = 0; i < sizeof BOLT / sizeof BOLT[0]; ++i) {
        if (same(name, size, BOLT[i])) {
            return true;
        }
    }
    return false;
}

bool bolt_second_mesh(const char *name, size_t size)
{
    return same(name, size, "shot2") || same(name, size, "shot01");
}

uint32_t bolt_colour_of(bolt_colours_t *colours, uint32_t key, uint32_t now)
{
    uint32_t oldest = 0;
    uint32_t i;

    if (key == 0u) {
        return BOLT_RED;
    }
    for (i = 0; i < BOLTS_MOST; ++i) {
        if (colours->bolt[i].key == key) {
            oldest = i;
            if (now - colours->bolt[i].seen <= BOLT_GONE_MS) {
                colours->bolt[i].seen = now;
                return colours->bolt[i].colour;
            }
            break;
        }
        if (colours->bolt[i].key == 0u ||
            (colours->bolt[oldest].key != 0u &&
             now - colours->bolt[i].seen > now - colours->bolt[oldest].seen)) {
            oldest = i;
        }
    }
    colours->bolt[oldest].key    = key;
    colours->bolt[oldest].seen   = now;
    colours->bolt[oldest].colour = colours->next;
    colours->next = (colours->next == BOLT_RED) ? BOLT_GREEN : BOLT_RED;
    return colours->bolt[oldest].colour;
}
