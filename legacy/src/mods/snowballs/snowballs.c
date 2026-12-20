/* snowballs.c: see snowballs.h. The install and the switch. */
#include "snowballs.h"

#include "ball_cloud.h"
#include "ball_draw.h"
#include "ball_hud.h"
#include "ball_impact.h"
#include "ball_sites.h"

#include "common/host_image.h"
#include "common/ini.h"
#include "common/logging.h"
#include "common/made_wave.h"
#include "common/model_view.h"
#include "common/world_draw.h"

#include <windows.h>

#include <stdbool.h>

/* Off, so a settings file that predates the key leaves the game as it was. The shipped
 * engine_fixes.ini writes the same 0. */
#define SNOWBALLS_DEFAULT false
#define POLL_INTERVAL_MS  1000u

static struct {
    bool         tried;
    bool         installed;
    bool         enabled;
    bool         polled;
    ULONGLONG    last_poll;
    ball_sites_t sites;
} balls;

bool snowballs_live(void)
{
    return balls.installed && balls.enabled;
}

void snowballs_poll(void)
{
    ULONGLONG now = GetTickCount64();
    bool      enabled;

    if (!balls.installed || (balls.polled && now - balls.last_poll < POLL_INTERVAL_MS)) {
        return;
    }
    balls.polled    = true;
    balls.last_poll = now;
    enabled = ini_read_bool(SNOWBALLS_SECTION, "Snowballs", SNOWBALLS_DEFAULT);
    if (enabled != balls.enabled) {
        balls.enabled = enabled;
        if (enabled) {
            log_info("Snowballs=1: grenades are snowballs from the next frame");
            ball_draw_reset_report();
            ball_impact_reset_report();
        } else {
            log_info("Snowballs=0: grenades look as the game draws them, every hook only "
                     "forwards to the engine");
        }
    }
}

void snowballs_install(void)
{
    bool icon;
    bool bursts;

    if (balls.tried) {
        return;
    }
    balls.tried = true;
    log_init("snowballs", false);
    if (!host_image_resolve()) {
        log_error("no 32-bit host image, so no snowballs");
        return;
    }
    if (!world_draw_resolve() || !model_view_resolve() || !ball_sites_resolve(&balls.sites) ||
        !made_wave_resolve()) {
        log_warning("a location the snowballs need did not resolve, nothing is installed");
        return;
    }
    /* A detour cannot be taken out, so they go after every location has resolved. The ball comes
     * first: a snowball that goes off in fire is better than a grenade that goes off in snow. */
    if (!ball_draw_install()) {
        return;
    }
    icon   = ball_hud_install(&balls.sites);
    bursts = ball_cloud_install() && ball_impact_install(&balls.sites);
    balls.installed = true;
    log_info("installed: the ball yes, its picture on the status bar %s, the burst of snow %s. "
             "This machine's own picture, in a session too; off unless [snowballs] Snowballs=1, "
             "read again about once a second", icon ? "yes" : "no",
             bursts ? "yes" : "NO, a snowball goes off as a grenade does");
    snowballs_poll();
    if (!balls.enabled) {
        log_info("Snowballs=0: every hook only forwards to the engine");
    }
}
