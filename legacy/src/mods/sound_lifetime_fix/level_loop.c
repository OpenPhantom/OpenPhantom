/* level_loop.c: a background sound placed in a level runs without a break.
 *
 * ============================== What is actually broken =======================================
 *
 * A level places its background sounds as points, each naming a sound call, and the call's flag
 * word says whether the file loops. Otoh Gunga places rumble.wav nine times. Seven of the calls
 * carry the loop bit and two do not: the one in the tube between the first two bubbles, and one
 * in the bubbles further in.
 *
 * Such a point does not fall silent. The engine's walk over the level's points starts a point
 * again whenever its voice has ended, but it looks at each point only when the level clock's
 * milliseconds plus the point's index divide by eight. So the rumble plays its three seconds,
 * stops, stays away for a moment and starts from the beginning, for as long as the player stands
 * there.
 *
 * Four more levels have the same slip on a sound they loop elsewhere: the Federation ship, the
 * queen's level, Coruscant and the assault, thirteen points in all.
 *
 * ============================== What this does ================================================
 *
 * The walk's call that starts a point is redirected. When the point is one of those, its call
 * carries the loop bit while the engine starts it, and is put back afterwards, so the level's own
 * record never changes and a mover that shares the call plays it as before. The engine already
 * ends a looping voice when the player leaves its range and starts it again on the way back.
 */
#include "level_loop.h"

#include "level_loop_rule.h"

#include "common/ini.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/patch.h"
#include "common/signature.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* --- the plain start in bapsound_updatePlaces, 0x0041655A in retail ----------------------------
 * The debug tag, the point's position, its voice handle and its sound call, then the call at
 * 0x00416576. The arm above it, for a point with a choice of files, calls another routine. */
static const uint8_t SIG_START_PLACE[] = {
    0xC7, 0x05, 0x00, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00,  /* mov [tag],7                */
    0x8B, 0x55, 0xF8, 0x83, 0xC2, 0x10, 0x52,                    /* push &place->pos           */
    0x8B, 0x45, 0xF8, 0x83, 0xC0, 0x38, 0x50,                    /* push &place->channel       */
    0x8B, 0x4D, 0xF4, 0x51,                                      /* push the sound call        */
    0xE8, 0x00, 0x00, 0x00, 0x00,                                /* call bapsound_playCall     */
    0x83, 0xC4, 0x0C                                             /* add esp,0xC                */
};
static const uint8_t MSK_START_PLACE[] = {
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_START_PLACE == sizeof MSK_START_PLACE,
               "the place start pattern and its mask are different lengths");
#define START_PLACE_CALL_OFFSET 0x1Cu

/* The head of bapsound_playCall, where the level pointer's address is read from. */
static const uint8_t PLAY_CALL_HEAD[] = { 0x55, 0x8B, 0xEC, 0x51, 0xA1 };
#define PLAY_CALL_LEVEL_OPERAND 5u

/* The level's four words, and the two records, 0x3C and 0x40 bytes. */
#define LEVEL_PLACE_COUNT   0xCBCu
#define LEVEL_PLACES        0xCC0u
#define LEVEL_CALL_COUNT    0xCC4u
#define LEVEL_CALLS         0xCC8u
#define LEVEL_TABLE_MAX     4096u

#define SOUND_NAME_SIZE     24u

typedef struct sound_place {
    char     name[16];
    float    position[3];
    float    interval;
    float    jitter;
    uint32_t variants;
    float    next_trigger;
    int32_t  sound_call;
    int32_t  active;
    int32_t  active_authored;
    int32_t  channel;
} sound_place_t;
_Static_assert(sizeof(sound_place_t) == 0x3C, "a sound place is 0x3C bytes");
_Static_assert(offsetof(sound_place_t, channel) == 0x38, "the voice handle is at +0x38");

typedef struct sound_call {
    char     name[SOUND_NAME_SIZE];
    uint32_t flags;
    uint8_t  rest[0x24];
} sound_call_t;
_Static_assert(sizeof(sound_call_t) == 0x40, "a sound call is 0x40 bytes");

typedef void (__cdecl *play_call_fn_t)(uint32_t call, int32_t *handle, const void *position);

typedef struct level_sounds {
    const sound_place_t *places;
    uint32_t             place_count;
    sound_call_t        *calls;
    uint32_t             call_count;
} level_sounds_t;

static struct {
    play_call_fn_t play_call;
    uintptr_t      level_cell;
    uint32_t       looped;
} loop;

static bool read_level(level_sounds_t *out)
{
    uint32_t level = 0;
    uint32_t places = 0;
    uint32_t calls = 0;

    if (!memory_try_read_u32(loop.level_cell, &level) || level == 0u ||
        !memory_try_read_u32(level + LEVEL_PLACE_COUNT, &out->place_count) ||
        !memory_try_read_u32(level + LEVEL_PLACES, &places) ||
        !memory_try_read_u32(level + LEVEL_CALL_COUNT, &out->call_count) ||
        !memory_try_read_u32(level + LEVEL_CALLS, &calls) || places == 0u || calls == 0u ||
        out->place_count > LEVEL_TABLE_MAX || out->call_count > LEVEL_TABLE_MAX ||
        !memory_try_readable(places, out->place_count * sizeof(sound_place_t)) ||
        !memory_try_readable(calls, out->call_count * sizeof(sound_call_t))) {
        return false;
    }
    out->places = (const sound_place_t *)(uintptr_t)places;
    out->calls  = (sound_call_t *)(uintptr_t)calls;
    return true;
}

static bool looped_elsewhere(const level_sounds_t *level, const char *name)
{
    uint32_t i;

    for (i = 0; i < level->place_count; ++i) {
        uint32_t index = (uint32_t)level->places[i].sound_call;

        if (index < level->call_count && level_loop_is_looped(level->calls[index].flags) &&
            _strnicmp(level->calls[index].name, name, SOUND_NAME_SIZE) == 0) {
            return true;
        }
    }
    return false;
}

/* The point behind a voice handle, or NULL when the handle is not one of the level's points. */
static const sound_place_t *place_of(const level_sounds_t *level, const int32_t *handle)
{
    uintptr_t first = (uintptr_t)level->places + offsetof(sound_place_t, channel);
    uintptr_t at = (uintptr_t)handle;

    if (at < first || (at - first) % sizeof(sound_place_t) != 0u ||
        (at - first) / sizeof(sound_place_t) >= level->place_count) {
        return NULL;
    }
    return &level->places[(at - first) / sizeof(sound_place_t)];
}

static void __cdecl hook_start_place(uint32_t call, int32_t *handle, const void *position)
{
    level_sounds_t       level = { 0 };
    const sound_place_t *place;
    sound_call_t        *record;
    uint32_t             authored;

    if (!read_level(&level) || call >= level.call_count ||
        (place = place_of(&level, handle)) == NULL) {
        loop.play_call(call, handle, position);
        return;
    }
    record = &level.calls[call];
    if (!level_loop_is_missing(record->flags, place->interval, place->jitter, place->variants,
                               looped_elsewhere(&level, record->name))) {
        loop.play_call(call, handle, position);
        return;
    }
    authored = record->flags;
    record->flags = authored | SOUND_CALL_LOOP;
    loop.play_call(call, handle, position);
    record->flags = authored;

    ++loop.looped;
    if (loop.looped <= 8u) {
        log_info("%.24s at %.1f %.1f %.1f is started as a loop, like the level's others: its own "
                 "call, %u, lacks the loop bit (%u this session)", record->name,
                 (double)place->position[0], (double)place->position[1],
                 (double)place->position[2], (unsigned)call, (unsigned)loop.looped);
    }
}

void level_loop_install(void)
{
    uintptr_t site;
    uintptr_t call;
    uintptr_t target = 0;
    uint8_t   head[sizeof PLAY_CALL_HEAD];
    uint32_t  cell = 0;

    if (!ini_read_bool("sound_lifetime_fix", "LoopLevelSounds", true)) {
        log_info("LoopLevelSounds is off: a background sound without its loop bit stops and "
                 "starts again");
        return;
    }
    site = signature_find_unique(SIG_START_PLACE, MSK_START_PLACE, sizeof SIG_START_PLACE);
    if (site == 0) {
        log_warning("the level sound walk did not resolve, so a background sound without its "
                    "loop bit still stops and starts again");
        return;
    }
    call = site + START_PLACE_CALL_OFFSET;
    if (!patch_read_call_target(call, &target) ||
        !memory_try_read(target, head, sizeof head) ||
        memcmp(head, PLAY_CALL_HEAD, sizeof head) != 0 ||
        !memory_try_read_u32(target + PLAY_CALL_LEVEL_OPERAND, &cell) ||
        !memory_is_inside_image(cell, sizeof cell)) {
        log_warning("the level sound walk's call at %08X does not lead where it should, so it is "
                    "left alone", (unsigned)call);
        return;
    }
    loop.play_call  = (play_call_fn_t)target;
    loop.level_cell = cell;
    if (patch_redirect_call(call, (const void *)hook_start_place) != PATCH_RESULT_OK) {
        log_warning("the level sound walk's call at %08X could not be redirected", (unsigned)call);
        return;
    }
    log_info("background sounds placed in a level are checked at %08X: one without the loop bit, "
             "in a level that loops the same sound elsewhere, is looped too", (unsigned)call);
}
