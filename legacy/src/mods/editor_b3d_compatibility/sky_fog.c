/* sky_fog.c: see sky_fog.h. */
#include "sky_fog.h"

#include "common/logging.h"
#include "common/signature.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* --- 0x00487A50, the engine's fog colour getter, 49 bytes ------------------------------------ *
 *
 *   8B 44 24 04  85 C0  74 08  8B 0D <red cell>    89 08     if (r) *r = red
 *   8B 44 24 08  85 C0  74 08  8B 15 <green cell>  89 10     if (g) *g = green
 *   8B 44 24 0C  85 C0  74 08  8B 0D <blue cell>   89 08     if (b) *b = blue
 *   C3
 *
 * cdecl, three pointers, each optional, each word one channel from 0 to 255. The cells are masked,
 * so the pattern is the shape of the routine and not where its data happens to sit. One match in
 * the retail image. Its setter, 0x00487A30, writes the same three cells and is what a level load
 * calls with the colour the level's author wrote into its header. */
static const uint8_t SIG_GET_FOG[] = {
    0x8B, 0x44, 0x24, 0x04, 0x85, 0xC0, 0x74, 0x08, 0x8B, 0x0D, 0x00, 0x00, 0x00, 0x00, 0x89, 0x08,
    0x8B, 0x44, 0x24, 0x08, 0x85, 0xC0, 0x74, 0x08, 0x8B, 0x15, 0x00, 0x00, 0x00, 0x00, 0x89, 0x10,
    0x8B, 0x44, 0x24, 0x0C, 0x85, 0xC0, 0x74, 0x08, 0x8B, 0x0D, 0x00, 0x00, 0x00, 0x00, 0x89, 0x08,
    0xC3
};
static const uint8_t MSK_GET_FOG[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF,
    0xFF
};
_Static_assert(sizeof SIG_GET_FOG == sizeof MSK_GET_FOG,
               "the fog colour getter's pattern and its mask are different lengths");

typedef void(__cdecl *get_fog_fn_t)(uint32_t *red, uint32_t *green, uint32_t *blue);

static get_fog_fn_t get_fog;

bool sky_fog_resolve(void)
{
    uintptr_t at;

    if (get_fog != NULL) {
        return true;
    }
    at = signature_find_unique(SIG_GET_FOG, MSK_GET_FOG, sizeof SIG_GET_FOG);
    if (at == 0) {
        log_warning("the engine's fog colour getter did not resolve, so a sky made here does not "
                    "meet the fog at the horizon");
        return false;
    }
    get_fog = (get_fog_fn_t)at;
    log_info("the fog colour is read through the engine's own getter at %08X", (unsigned)at);
    return true;
}

bool sky_fog_colour(uint32_t *out_rgb)
{
    uint32_t red = 0;
    uint32_t green = 0;
    uint32_t blue = 0;

    if (get_fog == NULL || out_rgb == NULL) {
        return false;
    }
    get_fog(&red, &green, &blue);
    *out_rgb = ((red & 0xFFu) << 16) | ((green & 0xFFu) << 8) | (blue & 0xFFu);
    return true;
}
