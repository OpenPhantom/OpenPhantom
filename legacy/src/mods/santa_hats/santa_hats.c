/* santa_hats.c: see santa_hats.h. The install, the switch and the shape's four numbers. */
#include "santa_hats.h"

#include "hat_cache.h"
#include "hat_draw.h"
#include "hat_spine.h"

#include "common/host_image.h"
#include "common/ini.h"
#include "common/logging.h"
#include "common/model_view.h"
#include "common/world_draw.h"

#include <windows.h>

#include <stdbool.h>
#include <string.h>

/* Off, so a settings file that predates the key leaves the game as it was. The shipped
 * engine_fixes.ini writes the same 0. */
#define HATS_DEFAULT     false
#define POLL_INTERVAL_MS 1000u

static struct {
    bool         tried;
    bool         installed;
    bool         enabled;
    bool         polled;
    ULONGLONG    last_poll;
    bool         styled;      /* the style has been read once */
    hat_style_t  style;
} hats;

bool santa_hats_live(void)
{
    return hats.installed && hats.enabled;
}

static void read_settings(void)
{
    bool enabled = ini_read_bool(SANTA_HATS_SECTION, "Hats", HATS_DEFAULT);

    if (enabled != hats.enabled) {
        hats.enabled = enabled;
        log_info(enabled ? "Hats=1: every character wears a hat from the next frame of a level"
                         : "Hats=0: no hats, the hook only forwards to the engine");
        if (enabled) {
            hat_draw_reset_report();
        }
    }
}

/* The four shape keys. The code defaults are hat_spine.h's standards, the numbers the shipped
 * engine_fixes.ini writes and the hat as it was first played; each is held to its range there,
 * and one that is not a number falls back to its standard. A change marks every hat to be built
 * again, once, the next time its model is drawn. */
static void read_style(void)
{
    hat_style_t style;

    style.size   = ini_read_float(SANTA_HATS_SECTION, "HatSize", HAT_SIZE_STANDARD);
    style.fold   = ini_read_float(SANTA_HATS_SECTION, "HatFold", HAT_FOLD_STANDARD);
    style.flop   = ini_read_float(SANTA_HATS_SECTION, "HatFlop", HAT_FLOP_STANDARD);
    style.bobble = ini_read_float(SANTA_HATS_SECTION, "BobbleSize", HAT_BOBBLE_STANDARD);
    hat_style_clamp(&style);
    if (hats.styled && memcmp(&style, &hats.style, sizeof style) == 0) {
        return;
    }
    log_info("%s HatSize=%.2f, HatFold=%.0f, HatFlop=%.2f, BobbleSize=%.2f",
             hats.styled ? "the hats are built again with" : "the hats are built with",
             (double)style.size, (double)style.fold, (double)style.flop, (double)style.bobble);
    hats.style  = style;
    hats.styled = true;
    hat_cache_set_style(&style);
}

void santa_hats_poll(void)
{
    ULONGLONG now = GetTickCount64();

    if (!hats.installed || (hats.polled && now - hats.last_poll < POLL_INTERVAL_MS)) {
        return;
    }
    hats.polled    = true;
    hats.last_poll = now;
    read_settings();
    read_style();
}

void santa_hats_install(void)
{
    if (hats.tried) {
        return;
    }
    hats.tried = true;
    log_init("santa_hats", false);
    if (!host_image_resolve()) {
        log_error("no 32-bit host image, so no hats");
        return;
    }
    if (!world_draw_resolve() || !model_view_resolve()) {
        log_warning("the engine's draw layer or model projection did not resolve, nothing is "
                    "installed");
        return;
    }
    /* The detour cannot be taken out, so it goes last, after every location has resolved. */
    if (!hat_draw_install()) {
        return;
    }
    hats.installed = true;
    log_info("installed. This machine's own picture, in a session too; off unless [santa_hats] "
             "Hats=1, read again about once a second");
    santa_hats_poll();
    if (!hats.enabled) {
        log_info("Hats=0: no hats, the hook only forwards to the engine");
    }
}
