/* sleigh_view.c: see sleigh_view.h.
 *
 * The level has sixteen camera settings and the floor under the player picks one. A script can
 * force one instead. For the length of the engine's camera routine one setting is the sleigh's and
 * is forced, and after it the level's own is back, so a saved game never holds either. The camera
 * eases from one setting to another by itself, and free look lets go while one is forced.
 */
#include "sleigh_view.h"

#include "common/cinematic_gate.h"
#include "common/detour.h"
#include "common/logging.h"
#include "common/memory.h"

#include <math.h>
#include <stdint.h>

#define CAMERA_LENT  (CAMERAS - 1u)
#define BEHIND       4.6f
#define ABOVE        2.1f
#define PITCH        344.0f          /* 16 degrees down */
#define PITCH_MOST   357.0f          /* the engine's easing does not cross 360 */
#define PITCH_LEAST  300.0f

/* For each degree of the nose. Diving, the camera rises and looks down over the sleigh. */
#define PITCH_NOSE   0.55f
#define ABOVE_NOSE   0.03f

static struct {
    ride_sites_t sites;
    detour_t     camera;
    bool         follow;
    float        nose;
} view;

void sleigh_view_follow(bool follow, float nose)
{
    view.follow = follow;
    view.nose = nose;
}

static level_camera_t behind_the_sleigh(void)
{
    level_camera_t camera = { .flags = 0u };

    camera.pitch = fmaxf(fminf(PITCH + view.nose * PITCH_NOSE, PITCH_MOST), PITCH_LEAST);
    camera.pitch_plain = camera.pitch;
    camera.off[1] = -BEHIND;
    camera.off[2] = ABOVE - view.nose * ABOVE_NOSE;
    camera.up_plain = camera.off[2];
    return camera;
}

static uint32_t __cdecl hook_camera_update(void)
{
    camera_update_fn_t original = (camera_update_fn_t)view.camera.original;
    uintptr_t          slot = *view.sites.level + LEVEL_CAMERAS +
                              CAMERA_LENT * sizeof(level_camera_t);
    level_camera_t     ours;
    level_camera_t     levels;
    uint32_t           chosen;
    uint32_t           answer;

    if (!view.follow || *view.sites.level == 0u || *view.sites.camera_forced != 0u ||
        cinematic_gate_script_owns_camera() || !memory_try_read(slot, &levels, sizeof levels)) {
        return original();
    }
    ours = behind_the_sleigh();
    if (!memory_try_write(slot, &ours, sizeof ours)) {
        return original();
    }
    chosen = *view.sites.camera_chosen;
    *view.sites.camera_chosen = CAMERA_LENT;
    *view.sites.camera_forced = 1u;
    answer = original();
    *view.sites.camera_forced = 0u;
    *view.sites.camera_chosen = chosen;
    (void)memory_try_write(slot, &levels, sizeof levels);
    return answer;
}

bool sleigh_view_install(const ride_sites_t *sites)
{
    view.sites = *sites;
    if (!detour_install(&view.camera, sites->camera, (const void *)hook_camera_update,
                        CAMERA_UPDATE_PROLOGUE)) {
        log_warning("the camera's detour could not be placed, so the sleigh flies under the "
                    "level's own cameras");
        return false;
    }
    return true;
}
