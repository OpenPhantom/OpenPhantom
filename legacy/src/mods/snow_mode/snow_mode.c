/* snow_mode.c: see snow_mode.h. The install, the settings and the one redirected call both
 * halves start from. */
#include "snow_mode.h"

#include "snow_cover.h"
#include "snow_field.h"
#include "snow_flakes.h"
#include "snow_floor.h"
#include "snow_footprints.h"
#include "snow_settle.h"
#include "snow_sites.h"

#include "common/host_image.h"
#include "common/ini.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/numeric.h"
#include "common/patch.h"
#include "common/world_project.h"

#include <windows.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Code defaults, the same numbers the shipped engine_fixes.ini writes. Snow off, so a settings
 * file that predates the key leaves the game as it was. */
#define SNOW_DEFAULT         false
#define FLAKES_DEFAULT       700
#define FLAKE_SIZE_DEFAULT   1.0f
#define FLAKE_SIZE_LEAST     0.5f
#define FLAKE_SIZE_MOST      3.0f
#define FALL_SPEED_DEFAULT   1.0f
#define FALL_SPEED_LEAST     0.25f
#define FALL_SPEED_MOST      3.0f
#define FLOOR_COVER_DEFAULT  0.7f

#define POLL_INTERVAL_MS     1000u
#define CALL_LENGTH          5u

typedef int32_t (__cdecl *submit_world_fn_t)(void *world, const float *view, int32_t count);

static struct {
    bool              tried;
    bool              hooked;       /* the submission call goes through hook_submit_world */
    bool              enabled;
    bool              polled;
    ULONGLONG         last_poll;
    uint32_t          flakes;
    float             flake_size;
    float             fall_speed;
    float             floor_cover;
    bool              footprints;   /* [snow_mode] Footprints */
    bool              settle;       /* [snow_mode] Settle */
    snow_engine_t     engine;
    submit_world_fn_t submit_original;
    patch_journal_t   journal;
    patch_journal_t   settle_journal;
    patch_journal_t   print_journal;
} snow;

/* Snow is wanted: installed and switched on. A multiplayer session does not change that: the
 * snow is this machine's own picture and nothing of it reaches the other players. */
static bool snow_wanted(void)
{
    return snow.hooked && snow.enabled;
}

bool snow_mode_live(void)
{
    return snow_wanted() && !snow_cover_holds();
}

uint32_t snow_mode_flakes(void)
{
    return snow.flakes;
}

float snow_mode_flake_size(void)
{
    return snow.flake_size;
}

float snow_mode_fall_speed(void)
{
    return snow.fall_speed;
}

bool snow_mode_settle(void)
{
    return snow.settle;
}

float snow_mode_floor_cover(void)
{
    return snow.floor_cover;
}

static void read_settings(void)
{
    bool    enabled = ini_read_bool(SNOW_MODE_SECTION, "Snow", SNOW_DEFAULT);
    int32_t flakes = ini_read_int(SNOW_MODE_SECTION, "Flakes", FLAKES_DEFAULT);
    float   size = ini_read_float(SNOW_MODE_SECTION, "FlakeSize", FLAKE_SIZE_DEFAULT);
    float   speed = ini_read_float(SNOW_MODE_SECTION, "FallSpeed", FALL_SPEED_DEFAULT);
    float   cover = ini_read_float(SNOW_MODE_SECTION, "FloorCover", FLOOR_COVER_DEFAULT);
    bool    prints = ini_read_bool(SNOW_MODE_SECTION, "Footprints", false);
    bool    settles = ini_read_bool(SNOW_MODE_SECTION, "Settle", false);

    if (flakes < 0) {
        flakes = 0;
    } else if ((uint32_t)flakes > SNOW_FIELD_MAX_FLAKES) {
        flakes = (int32_t)SNOW_FIELD_MAX_FLAKES;
    }
    if (!numeric_is_finite(size)) {
        size = FLAKE_SIZE_DEFAULT;
    }
    if (!numeric_is_finite(speed)) {
        speed = FALL_SPEED_DEFAULT;
    }
    if (!numeric_is_finite(cover)) {
        cover = FLOOR_COVER_DEFAULT;
    }
    snow.flakes      = (uint32_t)flakes;
    snow.flake_size  = numeric_clamp(size, FLAKE_SIZE_LEAST, FLAKE_SIZE_MOST);
    snow.fall_speed  = numeric_clamp(speed, FALL_SPEED_LEAST, FALL_SPEED_MOST);
    snow.floor_cover = numeric_clamp(cover, 0.0f, 1.0f);
    if (prints != snow.footprints || settles != snow.settle) {
        log_info("Footprints=%d, Settle=%d (each draws only while snow does)",
                 prints ? 1 : 0, settles ? 1 : 0);
    }
    snow.footprints = prints;
    snow.settle     = settles;
    if (enabled != snow.enabled) {
        snow.enabled = enabled;
        log_info("Snow=%d: %s (Flakes=%u, FlakeSize=%.2f, FallSpeed=%.2f, FloorCover=%.2f)",
                 enabled ? 1 : 0,
                 enabled ? "snow is drawn from the next frame of a level"
                         : "nothing is drawn, every hook only forwards to the engine",
                 (unsigned)snow.flakes, (double)snow.flake_size, (double)snow.fall_speed,
                 (double)snow.floor_cover);
        if (enabled) {
            snow_settle_restart();
            snow_flakes_reset();
            snow_floor_reset_report();
        }
    }
}

void snow_mode_poll(void)
{
    ULONGLONG now = GetTickCount64();

    if (!snow.hooked || (snow.polled && now - snow.last_poll < POLL_INTERVAL_MS)) {
        return;
    }
    snow.polled    = true;
    snow.last_poll = now;
    read_settings();
}

/* bapvrt_submitWorld's one call, redirected. A live frame reads the camera the world is drawn
 * with, opens the floor lists, lets the engine draw the world, draws the floors' snow, and tells
 * the flakes that this frame has a world in it. */
static int32_t __cdecl hook_submit_world(void *world, const float *view, int32_t count)
{
    snow_frame_t frame;
    bool         seen;
    bool         live;
    int32_t      result;

    snow_mode_poll();
    seen = view != NULL && memory_try_read((uintptr_t)view, frame.view, sizeof frame.view) &&
           world_eye_from_view(frame.view, frame.eye);
    if (seen && snow_wanted()) {
        snow_cover_frame((uint32_t)(uintptr_t)world, frame.eye);
    }
    live = seen && snow_mode_live();
    if (seen) {
        /* After the cover has judged this level, never before it. */
        snow_footprints_shelter(snow_cover_player_sheltered());
        snow_footprints_apply(snow_wanted() && snow_cover_stands() && snow.footprints,
                              snow.floor_cover, snow_settle_floor_factor(snow.settle));
    }
    if (live) {
        snow_settle_tick(snow_flakes_frame_step());
        snow_floor_begin(world, &frame);
    }
    result = snow.submit_original(world, view, count);
    if (live) {
        snow_floor_end();
        snow_flakes_note_world(&frame);
    }
    return result;
}

/* One call repointed through a journal, only while it still goes where it was resolved to. */
static bool redirect(patch_journal_t *journal, uintptr_t call, uintptr_t expected,
                     const void *destination)
{
    uintptr_t current = 0;
    uint32_t  displacement;

    if (!patch_read_call_target(call, &current) || current != expected) {
        log_warning("the call at %08X no longer goes to %08X", (unsigned)call,
                    (unsigned)expected);
        return false;
    }
    displacement = (uint32_t)((uintptr_t)destination - (call + CALL_LENGTH));
    return patch_journal_write_u32(journal, call + 1u, displacement) == PATCH_RESULT_OK;
}

/* Both redirects or neither. */
static bool place_redirects(bool floors)
{
    const void *face = floors ? snow_floor_prepare(&snow.engine) : NULL;

    /* The original is known before the call can reach the hook. */
    snow.submit_original = (submit_world_fn_t)snow.engine.submit_target;
    patch_journal_reset(&snow.journal);
    if (!redirect(&snow.journal, snow.engine.submit_call, snow.engine.submit_target,
                  (const void *)hook_submit_world) ||
        (floors && !redirect(&snow.journal, snow.engine.face_call, snow.engine.face_target,
                             face))) {
        patch_journal_undo(&snow.journal);
        log_error("a call could not be redirected, every write is put back and snow mode "
                  "stays off");
        return false;
    }
    snow.hooked = true;
    if (floors) {
        snow_floor_activate();
        log_info("snow on floors installed: the opaque world face call at %08X goes through "
                 "snow_mode (drawNGon %08X)", (unsigned)snow.engine.face_call,
                 (unsigned)snow.engine.face_target);
    }
    log_info("the world submission call at %08X goes through snow_mode (bapvrt_submitWorld "
             "%08X)", (unsigned)snow.engine.submit_call, (unsigned)snow.engine.submit_target);
    return true;
}

/* The two Festive switches' own writes, each in a journal of its own so one that refuses
 * takes back only itself and the snow stands. Both run on the frame callback, so they are
 * placed only once the falling snow's hook stands. */
static void place_extras(void)
{
    patch_journal_reset(&snow.settle_journal);
    if (snow_settle_resolve()) {
        if (redirect(&snow.settle_journal, snow_settle_call(0u), snow_settle_target(),
                     snow_settle_hook()) &&
            redirect(&snow.settle_journal, snow_settle_call(1u), snow_settle_target(),
                     snow_settle_hook())) {
            snow_settle_activate();
        } else {
            patch_journal_undo(&snow.settle_journal);
            log_warning("settle: a level start call could not be redirected, both are put "
                        "back and Settle has no effect");
        }
    }
    patch_journal_reset(&snow.print_journal);
    if (snow_footprints_resolve() && !snow_footprints_place(&snow.print_journal)) {
        patch_journal_undo(&snow.print_journal);
        log_warning("footprints: the wet test could not be repointed, so Footprints has no "
                    "effect");
    }
}

void snow_mode_install(void)
{
    bool draw = false;
    bool floors = false;
    bool flakes = false;

    if (snow.tried) {
        return;
    }
    snow.tried = true;
    log_init("snow_mode", false);
    if (!host_image_resolve()) {
        log_error("no 32-bit host image, snow mode stays off");
        return;
    }
    snow_sites_resolve(&snow.engine, &draw, &floors, &flakes);
    (void)snow_cover_resolve();
    if (!draw) {
        log_warning("the draw layer did not resolve, nothing is installed");
        return;
    }
    if (!place_redirects(floors)) {
        return;
    }
    /* The frame hook is a detour and cannot be taken out, so it goes last. */
    if (flakes) {
        flakes = snow_flakes_install();
    }
    if (!flakes && !floors) {
        snow.hooked = false;
        patch_journal_undo(&snow.journal);
        log_warning("neither half could be installed, the redirect is put back and snow mode "
                    "stays off");
        return;
    }
    patch_journal_reset(&snow.journal);
    if (flakes) {
        place_extras();
    } else {
        log_warning("Footprints and Settle need the falling snow's frame hook, so neither "
                    "has any effect");
    }
    log_info("installed: falling snow %s, snow on floors %s. This machine's own picture, in a "
             "session too; off unless [snow_mode] Snow=1, read again about once a second",
             flakes ? "yes" : "NO", floors ? "yes" : "NO");
    snow_mode_poll();
    if (!snow.enabled) {
        log_info("Snow=0: nothing is drawn, every hook only forwards to the engine (Flakes=%u, "
                 "FlakeSize=%.2f, FallSpeed=%.2f, FloorCover=%.2f)", (unsigned)snow.flakes,
                 (double)snow.flake_size, (double)snow.fall_speed, (double)snow.floor_cover);
    }
}
