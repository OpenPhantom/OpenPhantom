/* snowman_light.c: see snowman_light.h.
 *
 * Both patterns were counted against the retail image and match exactly once; the address quoted
 * with each is where it matched there.
 */
#include "snowman_light.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/numeric.h"
#include "common/signature.h"

#include <stddef.h>

/* baplight_resolveVertexColour(corner, rgba, ambient): the light on a corner of the level, 0 to 255
 * a channel and sometimes over, from the level's lamps, the moving lights and the ambient light. */
typedef void (__cdecl *vertex_light_fn_t)(void *corner, float rgba[4], float ambient);

/* The level's record. */
#define LEVEL_AMBIENT 0x60u       /* float, 0 to 1 */
#define LEVEL_CORNERS 0x9Cu       /* the corners, 0x20 bytes each, the place first */
#define CORNER_SIZE   0x20u

#define FULL          255.0f
#define COLOUR_KEPT   0.5f
#define LEAST         0.12f

#define X 0x00   /* a masked byte in the patterns below */

/* --- 0x004075C6  baplight_resolveVertexColour ---------------------------------------------------
 *   55 8B EC 83 EC 08              push ebp / mov ebp,esp / sub esp,8
 *   D9 45 10 D8 0D <255>           the ambient light to 255
 *   8B 45 0C D9 18                 into the first channel
 *   8B 4D 0C 8B 55 0C 8B 02 89 41 04   and the second */
static const uint8_t SIG_LIGHT[] = {
    0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0xD9, 0x45, 0x10, 0xD8, 0x0D, X, X, X, X, 0x8B, 0x45,
    0x0C, 0xD9, 0x18, 0x8B, 0x4D, 0x0C, 0x8B, 0x55, 0x0C, 0x8B, 0x02, 0x89, 0x41, 0x04
};
static const uint8_t MSK_LIGHT[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_LIGHT == sizeof MSK_LIGHT, "mask length");

/* --- 0x00449C53  Plr_TickBladeLight puts the blade's light into the level -----------------------
 *   81 C2 18 02 00 00 52           the light in the player's record
 *   6A 00 A1 <level> 50            the level, a pointer                     (+0x0A)
 *   E8 <rel32> 83 C4 0C 8B E5 5D C3
 * candy_canes redirects the call, whose distance is masked. */
static const uint8_t SIG_LEVEL[] = {
    0x81, 0xC2, 0x18, 0x02, 0x00, 0x00, 0x52, 0x6A, 0x00, 0xA1, X, X, X, X, 0x50, 0xE8, X, X, X,
    X, 0x83, 0xC4, 0x0C, 0x8B, 0xE5, 0x5D, 0xC3
};
static const uint8_t MSK_LEVEL[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0,
    0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_LEVEL == sizeof MSK_LEVEL, "mask length");
#define LEVEL_CELL 0x0Au

#undef X

enum {
    SITE_LIGHT,
    SITE_LEVEL,
    SITE_COUNT
};

static signature_t sites[SITE_COUNT] = {
    SIGNATURE_ENTRY_MASKED("baplight_resolveVertexColour", SIG_LIGHT, MSK_LIGHT),
    SIGNATURE_ENTRY_MASKED("the level being played", SIG_LEVEL, MSK_LEVEL)
};

static struct {
    vertex_light_fn_t        light;
    const volatile uint32_t *level;       /* 0x008A0060 */
} engine;

bool snowman_light_resolve(void)
{
    uint32_t cell = 0;

    if (signature_resolve_table(sites, SITE_COUNT) != SITE_COUNT ||
        !memory_read_image_cell(sites[SITE_LEVEL].address + LEVEL_CELL, sizeof cell, &cell)) {
        log_warning("the engine's light on the floor did not resolve (see the lines above)");
        return false;
    }
    engine.light = (vertex_light_fn_t)sites[SITE_LIGHT].address;
    engine.level = (const volatile uint32_t *)(uintptr_t)cell;
    return true;
}

/* The record of a corner, or 0. */
static uint32_t record_of(uint32_t corner)
{
    uint32_t level = *engine.level;
    uint32_t corners = 0;

    if (level == 0u || !memory_try_read(level + LEVEL_CORNERS, &corners, sizeof corners) ||
        corners == 0u) {
        return 0u;
    }
    return corners + corner * CORNER_SIZE;
}

bool snowman_corner(uint32_t corner, float at[3])
{
    uint32_t record = record_of(corner);

    return record != 0u && memory_try_read(record, at, 3u * sizeof at[0]);
}

bool snowman_light(uint32_t corner, float light[3])
{
    uint32_t record = record_of(corner);
    float    rgba[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    float    ambient = 0.0f;
    float    grey;
    int      k;

    if (record == 0u || !memory_try_read(*engine.level + LEVEL_AMBIENT, &ambient, sizeof ambient)) {
        return false;
    }
    engine.light((void *)(uintptr_t)record, rgba, ambient);
    for (k = 0; k < 3; ++k) {
        if (!numeric_is_finite(rgba[k])) {
            return false;
        }
        light[k] = numeric_clamp(rgba[k] / FULL, 0.0f, 1.0f);
    }
    grey = (light[0] + light[1] + light[2]) / 3.0f;
    for (k = 0; k < 3; ++k) {
        light[k] = numeric_clamp(grey + (light[k] - grey) * COLOUR_KEPT, LEAST, 1.0f);
    }
    return true;
}
