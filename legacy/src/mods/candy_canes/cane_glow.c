/* cane_glow.c: see cane_glow.h. */
#include "cane_glow.h"

#include "candy_canes.h"
#include "cane_colour.h"

#include "common/detour.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/patch.h"

#include <stddef.h>
#include <stdint.h>

static struct {
    cane_sites_t sites;
    detour_t     halo;
    bool         own;
} glow;

static void __cdecl hook_halo_draw(void *object, int32_t slot)
{
    halo_draw_fn_t original = (halo_draw_fn_t)glow.halo.original;
    uintptr_t      at = glow.sites.halos + (uint32_t)slot * HALO_SIZE + HALO_COLOUR;
    uint32_t       before = 0;
    bool           changed = false;

    if (candy_canes_live() && (uint32_t)slot < HALO_SLOTS &&
        memory_try_read(at, &before, sizeof before)) {
        uint32_t wanted = cane_colour_glow(before, glow.own);

        changed = wanted != before && memory_try_write(at, &wanted, sizeof wanted);
    }
    original(object, slot);
    if (changed) {
        (void)memory_try_write(at, &before, sizeof before);
    }
}

static void __cdecl hook_apply_light(void *level, uint32_t pool, void *light)
{
    uintptr_t at = (uintptr_t)light + LIGHT_COLOUR;
    float     before[3];
    bool      changed;

    changed = candy_canes_live() && !glow.own && light != NULL &&
              memory_try_read(at, before, sizeof before) &&
              memory_try_write(at, CANE_FLOOR_LIGHT, sizeof before);
    ((apply_light_fn_t)glow.sites.apply_light)(level, pool, light);
    if (changed) {
        (void)memory_try_write(at, before, sizeof before);
    }
}

bool cane_glow_install(const cane_sites_t *sites)
{
    patch_result_t result;
    bool           halo;

    glow.sites = *sites;
    halo = detour_install(&glow.halo, sites->halo_draw, (const void *)hook_halo_draw,
                          HALO_DRAW_PROLOGUE);
    if (!halo) {
        log_warning("the detour on halo_draw at %08X could not be placed, so a candy cane keeps "
                    "the blade's glow", (unsigned)sites->halo_draw);
    }
    result = patch_redirect_call(sites->light_call, (const void *)hook_apply_light);
    if (result != PATCH_RESULT_OK) {
        log_warning("the blade light's call at %08X could not be redirected (%s), so a candy cane "
                    "throws the blade's light", (unsigned)sites->light_call,
                    patch_result_text(result));
    }
    return halo && result == PATCH_RESULT_OK;
}

void cane_glow_set_own(bool own)
{
    glow.own = own;
}
