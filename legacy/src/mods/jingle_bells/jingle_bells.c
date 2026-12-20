/* jingle_bells.c: see jingle_bells.h. The install, the switch, the two detours and the playing. */
#include "jingle_bells.h"

#include "bell_sites.h"

#include "common/bell_sound.h"
#include "common/detour.h"
#include "common/host_image.h"
#include "common/ini_switch.h"
#include "common/logging.h"
#include "common/made_wave.h"
#include "common/memory.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Three of each, taken in turn, so that two swings in a row are not the same. */
#define TURNS 3u
#define WAVES (TURNS * (uint32_t)BELL_SOUNDS)

/* Whole WAV files in memory, as the engine holds its own. They stay for as long as the process
 * does, because a channel can be playing one at any time. */
typedef struct wave {
    uint8_t header[MADE_WAVE_HEADER];
    int16_t samples[BELL_SAMPLES_MOST];
} wave_t;
_Static_assert(sizeof(wave_t) == MADE_WAVE_HEADER + BELL_SAMPLES_MOST * 2u,
               "the samples follow the header without a gap");

static const char *const NAMES[WAVES] = {
    "openphantom_bell1.wav", "openphantom_bell2.wav", "openphantom_bell3.wav",
    "openphantom_bell4.wav", "openphantom_bell5.wav", "openphantom_bell6.wav"
};

static struct {
    bool         tried;
    bool         reported;
    bool         warned;
    ini_switch_t on;
    bell_sites_t sites;
    detour_t     swing;
    detour_t     pick_up;
    uint32_t     turn;
    bool         made[WAVES];
    wave_t       wave[WAVES];
} bells = { .on = { .section = "jingle_bells", .key = "Bells" } };

static bool live(void)
{
    if (ini_switch_poll(&bells.on)) {
        log_info(bells.on.on ? "Bells=1: swings and pickups jingle from now on"
                             : "Bells=0: no bells, the hooks only forward to the engine");
        bells.reported = false;
    }
    return bells.on.on;
}

static void ring(bell_sound_t which, const float *at)
{
    uint32_t i = (uint32_t)which * TURNS + bells.turn % TURNS;

    ++bells.turn;
    if (!bells.made[i]) {
        uint32_t samples = bell_sound_render(which, i + 1u, bells.wave[i].samples,
                                             BELL_SAMPLES_MOST);

        made_wave_header(bells.wave[i].header, samples);
        bells.made[i] = true;
    }
    if (!made_wave_hold(NAMES[i], &bells.wave[i])) {
        if (!bells.warned) {
            bells.warned = true;
            log_warning("the engine has no sound record to give, so there are no bells for now");
        }
        return;
    }
    made_wave_play(NAMES[i], at);
    if (!bells.reported) {
        bells.reported = true;
        log_info("the first bells: %s", (which == BELL_SWING) ? "a swing" : "a pickup");
    }
}

/* Played where the swinger stands, because in a multiplayer session that can be a far player. */
static void __cdecl hook_start_swing(int32_t row)
{
    uint32_t object = 0;
    float    at[3];

    ((start_swing_fn_t)bells.swing.original)(row);
    if (live() && *bells.sites.player != 0u &&
        memory_try_read(*bells.sites.player + PLAYER_OBJECT, &object, sizeof object) &&
        object != 0u && memory_try_read(object + OBJECT_POSITION, at, sizeof at)) {
        ring(BELL_SWING, at);
    }
}

static void __cdecl hook_pick_up(uint32_t kind, void *object)
{
    uint32_t before = OBJECT_TAKEN;
    uint32_t after = 0;

    (void)memory_try_read((uintptr_t)object, &before, sizeof before);
    ((pick_up_fn_t)bells.pick_up.original)(kind, object);
    if ((before & OBJECT_TAKEN) == 0u && live() &&
        memory_try_read((uintptr_t)object, &after, sizeof after) &&
        (after & OBJECT_TAKEN) != 0u) {
        ring(BELL_PICKUP, NULL);
    }
}

void jingle_bells_install(void)
{
    bool swing;
    bool pick_up;

    if (bells.tried) {
        return;
    }
    bells.tried = true;
    log_init("jingle_bells", false);
    if (!host_image_resolve()) {
        log_error("no 32-bit host image, so no bells");
        return;
    }
    if (!bell_sites_resolve(&bells.sites) || !made_wave_resolve() ||
        !made_wave_play_resolve()) {
        log_warning("a location the bells need did not resolve, nothing is installed");
        return;
    }
    swing   = detour_install(&bells.swing, bells.sites.start_swing,
                             (const void *)hook_start_swing, START_SWING_PROLOGUE);
    pick_up = detour_install(&bells.pick_up, bells.sites.pick_up, (const void *)hook_pick_up,
                             PICK_UP_PROLOGUE);
    log_info("installed: bells on a swing %s, on a pickup %s. Only this machine hears them, in a "
             "session too; off unless [jingle_bells] Bells=1, read again about once a second",
             swing ? "yes" : "NO", pick_up ? "yes" : "NO");
}
