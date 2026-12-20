/* ball_hud.c: see ball_hud.h. */
#include "ball_hud.h"

#include "ball_icon.h"
#include "snowballs.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/patch.h"
#include "common/world_draw.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The weapon slots of the grenades: their pictures are the names "thermal", "gungball" and
 * "grenade" at 5, 6 and 7 of the table at 0x004B6410. */
#define WEAPON_THERMAL 5
#define WEAPON_GUNGAN  6
#define WEAPON_GRENADE 7

static struct {
    sprite_fn_t              sprite;
    quad_fn_t                quad;
    const volatile uint32_t *status;     /* the player's status record, a pointer */
    bool                     open;       /* the weapon picture of a grenade is being drawn */
    world_tl_vertex_t        vertices[BALL_ICON_VERTICES];
} hud;

static bool grenade_in_hand(void)
{
    uint32_t status = *hud.status;
    int32_t  weapon = 0;

    return status != 0u &&
           memory_try_read(status + STATUS_WEAPON, &weapon, sizeof weapon) &&
           (weapon == WEAPON_THERMAL || weapon == WEAPON_GUNGAN || weapon == WEAPON_GRENADE);
}

static void __cdecl hook_icon(void *texture, float left, float right, float top, float bottom,
                              uint32_t argb, float fill)
{
    snowballs_poll();
    hud.open = snowballs_live() && grenade_in_hand();
    hud.sprite(texture, left, right, top, bottom, argb, fill);
    hud.open = false;
}

/* The sprite's state is applied and its picture bound by now. The ball wants the state and no
 * picture. */
static void __cdecl hook_quad(world_tl_vertex_t *corners, int32_t count, uint32_t flags)
{
    if (hud.open && count == 4 && world_draw_ready()) {
        uint32_t built = ball_icon_build(&corners[0], &corners[2], hud.vertices);

        hud.open = false;
        if (built > 0u) {
            void *texture = world_draw_unbind();
            bool  drawn = world_draw_triangles(hud.vertices, built, WORLD_DRAW_CLIPPED);

            world_draw_rebind(texture);
            if (drawn) {
                return;
            }
        }
    }
    hud.quad(corners, count, flags);
}

bool ball_hud_install(const ball_sites_t *sites)
{
    patch_result_t result;

    hud.sprite = (sprite_fn_t)sites->sprite;
    hud.quad   = (quad_fn_t)sites->quad;
    hud.status = sites->status;

    /* The inner one first: alone it only forwards. */
    result = patch_redirect_call(sites->quad_call, (const void *)hook_quad);
    if (result == PATCH_RESULT_OK) {
        result = patch_redirect_call(sites->icon_call, (const void *)hook_icon);
    }
    if (result != PATCH_RESULT_OK) {
        log_warning("the weapon picture's calls at %08X and %08X could not be redirected (%s), "
                    "so the status bar shows a grenade", (unsigned)sites->icon_call,
                    (unsigned)sites->quad_call, patch_result_text(result));
        return false;
    }
    return true;
}
