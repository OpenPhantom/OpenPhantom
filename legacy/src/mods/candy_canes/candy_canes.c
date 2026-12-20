/* candy_canes.c: see candy_canes.h. The install, the switch and the look. */
#include "candy_canes.h"

#include "cane_draw.h"
#include "cane_glow.h"
#include "cane_shape.h"
#include "cane_sites.h"

#include "common/host_image.h"
#include "common/ini.h"
#include "common/logging.h"
#include "common/model_mesh.h"
#include "common/model_view.h"
#include "common/numeric.h"
#include "common/world_draw.h"

#include <windows.h>

#include <stdbool.h>
#include <stdint.h>

/* The code defaults, so a settings file that predates the keys leaves the game as it was. The
 * shipped engine_fixes.ini writes the same, and candy_canes_row.h in dev_overlay repeats the
 * numbers and their ranges. */
#define CANES_DEFAULT       false
#define STRAIGHT_DEFAULT    false
#define OWN_COLOURS_DEFAULT false
#define STRIPES_DEFAULT     8
#define THICKNESS_DEFAULT   1.0f
#define THICKNESS_LEAST     0.5f
#define THICKNESS_MOST      2.0f

/* The stick's radius at a thickness of 1. The engine's blade is 0.011 to 0.016 either side. */
#define RADIUS              0.015f

#define POLL_INTERVAL_MS    1000u

static struct {
    bool         tried;
    bool         installed;
    bool         enabled;
    bool         polled;
    ULONGLONG    last_poll;
    cane_sites_t sites;
} canes;

bool candy_canes_live(void)
{
    return canes.installed && canes.enabled;
}

static void read_look(void)
{
    cane_look_t look;
    int32_t     stripes = ini_read_int(CANDY_CANES_SECTION, "Stripes", STRIPES_DEFAULT);
    float       thickness = ini_read_float(CANDY_CANES_SECTION, "Thickness", THICKNESS_DEFAULT);

    if (stripes < (int32_t)CANE_STRIPES_LEAST) {
        stripes = (int32_t)CANE_STRIPES_LEAST;
    }
    if (stripes > (int32_t)CANE_STRIPES_MOST) {
        stripes = (int32_t)CANE_STRIPES_MOST;
    }
    if (!numeric_is_finite(thickness)) {
        thickness = THICKNESS_DEFAULT;
    }
    look.style.radius  = RADIUS * numeric_clamp(thickness, THICKNESS_LEAST, THICKNESS_MOST);
    look.style.stripes = (uint32_t)stripes;
    look.style.hooked  = !ini_read_bool(CANDY_CANES_SECTION, "StraightEnd", STRAIGHT_DEFAULT);
    look.own_colours   = ini_read_bool(CANDY_CANES_SECTION, "OwnColours", OWN_COLOURS_DEFAULT);
    cane_draw_set_look(&look);
    cane_glow_set_own(look.own_colours);
}

void candy_canes_poll(void)
{
    ULONGLONG now = GetTickCount64();
    bool      enabled;

    if (!canes.installed || (canes.polled && now - canes.last_poll < POLL_INTERVAL_MS)) {
        return;
    }
    canes.polled    = true;
    canes.last_poll = now;
    enabled = ini_read_bool(CANDY_CANES_SECTION, "CandyCanes", CANES_DEFAULT);
    if (enabled) {
        read_look();
    }
    if (enabled != canes.enabled) {
        canes.enabled = enabled;
        if (enabled) {
            log_info("CandyCanes=1: lightsabers are candy canes from the next frame");
            cane_draw_reset_report();
        } else {
            log_info("CandyCanes=0: lightsabers look as the game draws them, every hook only "
                     "forwards to the engine");
        }
    }
}

void candy_canes_install(void)
{
    bool glow;

    if (canes.tried) {
        return;
    }
    canes.tried = true;
    log_init("candy_canes", false);
    if (!host_image_resolve()) {
        log_error("no 32-bit host image, so no candy canes");
        return;
    }
    if (!world_draw_resolve() || !model_view_resolve() || !model_mesh_resolve() ||
        !cane_sites_resolve(&canes.sites)) {
        log_warning("a location the candy canes need did not resolve, nothing is installed");
        return;
    }
    /* A detour cannot be taken out, so they go after every location has resolved. */
    if (!cane_draw_install()) {
        return;
    }
    glow = cane_glow_install(&canes.sites);
    canes.installed = true;
    log_info("installed: the cane yes, its own glow and light %s. This machine's own picture, in a "
             "session too; off unless [candy_canes] CandyCanes=1, read again about once a second",
             glow ? "yes" : "no, see above");
    candy_canes_poll();
    if (!canes.enabled) {
        log_info("CandyCanes=0: every hook only forwards to the engine");
    }
}
