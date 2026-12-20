/* made_wave.c: see made_wave.h. Each pattern matches once in the retail image. */
#include "common/made_wave.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/patch.h"
#include "common/signature.h"

#include <stddef.h>
#include <string.h>

/* The engine's record of a wave by its name, or NULL; and a new one for a name it has none for,
 * NULL while the sound is off. */
typedef void *(__cdecl *find_ref_fn_t)(const char *name);
typedef void *(__cdecl *add_ref_fn_t)(const char *name);
/* bapsound_playByName: plays a wave by its file name, at a place or with `at` NULL and flags of 0
 * the same for both ears. */
typedef int32_t (__cdecl *play_by_name_fn_t)(int32_t cue, const char *name, int32_t *handle,
                                             const float *at, uint32_t flags);
#define SOUND_AT_A_PLACE 0x24u    /* as the player's own cries are played */
#define SOUND_REF_WAVE 0x38u   /* the loaded file in such a record, cleared at 0x0041708C */

#define X 0x00   /* a masked byte in the patterns below */

/* --- 0x00417043  bapsound_findRef, and bapsound_addExtraRef straight after it -------------------
 *   55 8B EC 8B 45 08 50           the name
 *   8B 0D <table> 51 E8 <rel32>    looked up in the hash
 *   83 C4 08 5D C3
 *   55 8B EC 83 EC 08 56 57        addExtraRef                              (+0x18)
 *   83 3D <sound on> 00 75 07 33 C0 E9 */
static const uint8_t SIG_REFS[] = {
    0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x08, 0x50, 0x8B, 0x0D, X, X, X, X, 0x51, 0xE8, X, X, X, X,
    0x83, 0xC4, 0x08, 0x5D, 0xC3, 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0x56, 0x57,
    0x83, 0x3D, X, X, X, X, 0x00, 0x75, 0x07, 0x33, 0xC0, 0xE9
};
static const uint8_t MSK_REFS[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_REFS == sizeof MSK_REFS, "mask length");
#define ADD_REF 0x18u

/* --- 0x00416799  inside bapsound_playName, its call to bapsound_playByName ----------------------
 *   C7 05 <tag> 01 00 00 00        the sound's tag
 *   8B 45 0C 50 6A 00 6A 00        the flags, no place, no handle
 *   8B 4D 08 51 6A FF              the name, no cue
 *   E8 <rel32> 83 C4 14            bapsound_playByName                      (+0x18) */
static const uint8_t SIG_PLAY[] = {
    0xC7, 0x05, X, X, X, X, 0x01, 0x00, 0x00, 0x00, 0x8B, 0x45, 0x0C, 0x50, 0x6A, 0x00, 0x6A,
    0x00, 0x8B, 0x4D, 0x08, 0x51, 0x6A, 0xFF, 0xE8, X, X, X, X, 0x83, 0xC4, 0x14
};
static const uint8_t MSK_PLAY[] = {
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_PLAY == sizeof MSK_PLAY, "mask length");
#define PLAY_CALL 0x18u

#undef X

static struct {
    bool          tried;
    find_ref_fn_t find_ref;        /* 0x00417043 */
    add_ref_fn_t  add_ref;         /* 0x0041705B */
    bool              play_tried;
    play_by_name_fn_t play;        /* 0x004171A1 */
} engine;

bool made_wave_resolve(void)
{
    if (!engine.tried) {
        uintptr_t site = signature_find_unique(SIG_REFS, MSK_REFS, sizeof SIG_REFS);

        engine.tried = true;
        if (site == 0) {
            log_warning("the engine's sound records did not resolve, so it cannot be given a sound "
                        "of ours");
        } else {
            engine.find_ref = (find_ref_fn_t)site;
            engine.add_ref  = (add_ref_fn_t)(site + ADD_REF);
        }
    }
    return engine.find_ref != NULL;
}

bool made_wave_hold(const char *name, const void *wave)
{
    uint32_t data = (uint32_t)(uintptr_t)wave;
    uint32_t record;

    if (engine.find_ref == NULL) {
        return false;
    }
    record = (uint32_t)(uintptr_t)engine.find_ref(name);
    if (record == 0u) {
        record = (uint32_t)(uintptr_t)engine.add_ref(name);
    }
    return record != 0u && memory_try_write(record + SOUND_REF_WAVE, &data, sizeof data);
}

bool made_wave_play_resolve(void)
{
    if (!engine.play_tried) {
        uintptr_t site = signature_find_unique(SIG_PLAY, MSK_PLAY, sizeof SIG_PLAY);
        uintptr_t target = 0;

        engine.play_tried = true;
        if (site == 0 || !patch_read_call_target(site + PLAY_CALL, &target)) {
            log_warning("the engine's call that plays a sound did not resolve, so no sound of ours "
                        "can be played");
        } else {
            engine.play = (play_by_name_fn_t)target;
        }
    }
    return engine.play != NULL;
}

void made_wave_play(const char *name, const float *at)
{
    if (engine.play != NULL) {
        (void)engine.play(-1, name, NULL, at, (at != NULL) ? SOUND_AT_A_PLACE : 0u);
    }
}

static void put(uint8_t *out, uint32_t value, uint32_t bytes)
{
    uint32_t i;

    for (i = 0; i < bytes; ++i) {
        out[i] = (uint8_t)(value >> (8u * i));
    }
}

void made_wave_header(uint8_t out[MADE_WAVE_HEADER], uint32_t samples)
{
    memcpy(&out[0], "RIFF", 4u);
    put(&out[4], MADE_WAVE_HEADER - 8u + samples * 2u, 4u);
    memcpy(&out[8], "WAVEfmt ", 8u);
    put(&out[16], 16u, 4u);                    /* the format chunk's size */
    put(&out[20], 1u, 2u);                     /* PCM */
    put(&out[22], 1u, 2u);                     /* one channel */
    put(&out[24], MADE_WAVE_RATE, 4u);
    put(&out[28], MADE_WAVE_RATE * 2u, 4u);
    put(&out[32], 2u, 2u);
    put(&out[34], 16u, 2u);
    memcpy(&out[36], "data", 4u);
    put(&out[40], samples * 2u, 4u);
}
