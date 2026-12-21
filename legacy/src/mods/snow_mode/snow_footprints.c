/* snow_footprints.c: see snow_footprints.h.
 *
 * Every pattern below was counted against the retail image and matches once there; the address
 * with each is where. The immediates the switch rewrites are masked, so a pattern still finds its
 * site with the switch on, and the value is checked separately before every write.
 */
#include "snow_footprints.h"

#include "snow_rules.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/print_pool.h"
#include "common/signature.h"

#include <windows.h>

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define X 0x00

/* --- 0x004385C9  the print pass's wet test -----------------------------------------------------
 *   A1 <cell>              mov eax,[the stepping thing]
 *   D9 80 08 01 00 00      fld [eax+0x108]        the game time of its last wet step
 *   D8 2D <cell>           fsubr [g_gameTime]     its age
 *   D8 1D <cell>           fcomp [0x004A84BC]     against 8.0                    (+0x13)
 *   DF E0 F6 C4 01 74 44   no print unless the age is under it
 *   C7 45 F4 06 00 00 00
 * Water, swamp and the water plane (materials 12 to 14) jump past this test at 0x004385B9 and
 * never print. A sweep of the image for the dword 0x004A84BC finds this operand and no other, so
 * repointing it changes nothing but this test. */
static const uint8_t SIG_WET[] = {
    0xA1, X, X, X, X, 0xD9, 0x80, 0x08, 0x01, 0x00, 0x00, 0xD8, 0x2D, X, X, X, X,
    0xD8, 0x1D, X, X, X, X, 0xDF, 0xE0, 0xF6, 0xC4, 0x01, 0x74, 0x44,
    0xC7, 0x45, 0xF4, 0x06, 0x00, 0x00, 0x00
};
static const uint8_t MSK_WET[] = {
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
#define WET_WINDOW_OPERAND 0x13u

/* --- 0x004385EE  the print's life --------------------------------------------------------------
 *   C7 45 FC <imm32>       mov [ebp-4],4.0        seconds the print stays    (+0x03)
 *   8B 0D <cell> 51 68 CD CC CC 3D               push 0.1, the pool slot's own life */
static const uint8_t SIG_LIFE[] = {
    0xC7, 0x45, 0xFC, X, X, X, X, 0x8B, 0x0D, X, X, X, X, 0x51, 0x68, 0xCD, 0xCC, 0xCC, 0x3D
};
static const uint8_t MSK_LIFE[] = {
    0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
#define LIFE_IMMEDIATE 0x03u

/* --- 0x0043AA99  fxprint_addToPoly's call to the decal add at 0x0041C4C0 -----------------------
 *   6A <imm8>              push 2                 its last argument            (+0x01)
 *   8B 4D 28 51 8B 55 2C 52 8B 45 24 50 8B 4D 20 51 8B 55 C8 52 8D 45 E0 50 8B 4D 14 51 E8
 * 0x0041C4C0 counts the decals already on the polygon (0x0041C4EA) and refuses a new one when
 * there are more than that argument times the word at 0x004AC538 (0x0041C521 to 0x0041C530). */
static const uint8_t SIG_CAP[] = {
    0x6A, X, 0x8B, 0x4D, 0x28, 0x51, 0x8B, 0x55, 0x2C, 0x52, 0x8B, 0x45, 0x24, 0x50, 0x8B,
    0x4D, 0x20, 0x51, 0x8B, 0x55, 0xC8, 0x52, 0x8D, 0x45, 0xE0, 0x50, 0x8B, 0x4D, 0x14, 0x51,
    0xE8
};
static const uint8_t MSK_CAP[] = {
    0xFF, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF
};
#define CAP_IMMEDIATE 0x01u

#undef X

_Static_assert(sizeof SIG_WET == sizeof MSK_WET, "mask length");
_Static_assert(sizeof SIG_LIFE == sizeof MSK_LIFE, "mask length");
_Static_assert(sizeof SIG_CAP == sizeof MSK_CAP, "mask length");

/* The float the wet test reads once the operand is repointed. The engine reads it with an x87
 * fcomp on the game thread; this module writes it on the same thread. */
static volatile float print_window = SNOW_PRINT_WINDOW_OFF;

static struct {
    bool      resolved;
    bool      placed;
    bool      on;            /* the print pass runs with our numbers */
    bool      waiting;       /* wanted, and the floor snow is still too thin */
    bool      sheltered;     /* the player is under a roof */
    bool      warned_decals;
    bool      reported;
    uintptr_t window_operand;
    uint32_t  shipped_cell;
    uintptr_t life_at;
    uintptr_t cap_at;
    uint8_t  *pool;
} prints;

static uint32_t float_bits(float value)
{
    uint32_t bits;

    memcpy(&bits, &value, sizeof bits);
    return bits;
}

static uintptr_t find(const uint8_t *bytes, const uint8_t *mask, size_t size, const char *what)
{
    uintptr_t site = signature_find_unique(bytes, mask, size);

    if (site == 0) {
        log_warning("footprints: %s did not resolve to one match", what);
    }
    return site;
}

/* The shipped state, each value read before it is believed. The pool is common/print_pool.c's
 * to find, the same walk of fxprint_tick decal_fix finds it by. */
static bool shipped(uintptr_t wet, uintptr_t life, uintptr_t cap, uint8_t *pool)
{
    uint32_t cell = 0;
    float    window = 0.0f;
    uint32_t life_bits = 0;
    uint8_t  cap_value = 0;

    if (!memory_read_image_cell(wet + WET_WINDOW_OPERAND, sizeof(float), &cell) ||
        !memory_read((uintptr_t)cell, &window, sizeof window) ||
        window != SNOW_PRINT_WINDOW_OFF ||
        !memory_read_u32(life + LIFE_IMMEDIATE, &life_bits) ||
        life_bits != float_bits(SNOW_PRINT_LIFE_OFF) ||
        !memory_read_u8(cap + CAP_IMMEDIATE, &cap_value) || cap_value != SNOW_PRINT_CAP_OFF ||
        pool == NULL) {
        log_warning("footprints: the print pass does not hold the shipped 8.0, 4.0 and 2, or its "
                    "pool lies outside the image, so the switch stays without effect");
        return false;
    }
    prints.window_operand = wet + WET_WINDOW_OPERAND;
    prints.shipped_cell   = cell;
    prints.life_at        = life + LIFE_IMMEDIATE;
    prints.cap_at         = cap + CAP_IMMEDIATE;
    prints.pool           = pool;
    return true;
}

bool snow_footprints_resolve(void)
{
    uintptr_t wet = find(SIG_WET, MSK_WET, sizeof SIG_WET, "the wet test (0x004385C9)");
    uintptr_t life = find(SIG_LIFE, MSK_LIFE, sizeof SIG_LIFE, "the print life (0x004385EE)");
    uintptr_t cap = find(SIG_CAP, MSK_CAP, sizeof SIG_CAP, "the polygon cap (0x0043AA99)");
    uint8_t  *pool = print_pool_resolve();

    if (pool == NULL) {
        log_warning("footprints: the print pool did not resolve (fxprint_tick, 0x0043A454)");
    }
    prints.resolved = wet != 0 && life != 0 && cap != 0 && shipped(wet, life, cap, pool);
    return prints.resolved;
}

bool snow_footprints_place(patch_journal_t *journal)
{
    if (!prints.resolved ||
        patch_journal_repoint_operand(journal, prints.window_operand, prints.shipped_cell,
                                      (uint32_t)(uintptr_t)&print_window) != PATCH_RESULT_OK) {
        return false;
    }
    prints.placed = true;
    log_info("footprints installed: the wet test's window at %08X reads %08X instead of %08X; "
             "print life at %08X, polygon cap at %08X, print pool at %08X",
             (unsigned)prints.window_operand, (unsigned)(uintptr_t)&print_window,
             (unsigned)prints.shipped_cell, (unsigned)prints.life_at, (unsigned)prints.cap_at,
             (unsigned)(uintptr_t)prints.pool);
    return true;
}

bool snow_footprints_installed(void)
{
    return prints.placed;
}

/* The life and the cap move together; the cap is put back first if the life refuses. */
static bool write_numbers(bool on)
{
    const uint8_t cap_from = (uint8_t)(on ? SNOW_PRINT_CAP_OFF : SNOW_PRINT_CAP_ON);
    const uint8_t cap_to = (uint8_t)(on ? SNOW_PRINT_CAP_ON : SNOW_PRINT_CAP_OFF);
    const float   life_from = on ? SNOW_PRINT_LIFE_OFF : SNOW_PRINT_LIFE_ON;
    const float   life_to = on ? SNOW_PRINT_LIFE_ON : SNOW_PRINT_LIFE_OFF;

    if (!patch_validate_bytes(prints.cap_at, &cap_from, sizeof cap_from) ||
        patch_write_u8(prints.cap_at, cap_to) != PATCH_RESULT_OK) {
        return false;
    }
    if (patch_repoint_operand(prints.life_at, float_bits(life_from), float_bits(life_to)) !=
        PATCH_RESULT_OK) {
        (void)patch_write_u8(prints.cap_at, cap_from);
        return false;
    }
    return true;
}

/* Said once each time the prints start waiting for the floor snow, never every second. */
static void note_waiting(bool waiting, float cover, float settle)
{
    if (waiting && !prints.waiting) {
        log_info("footprints waiting: the floor snow is thinner than %.2f (FloorCover %.2f "
                 "times settling %.2f)", (double)SNOW_PRINT_LEAST_GROUND, (double)cover,
                 (double)settle);
    }
    prints.waiting = waiting;
}

static void set_window(void)
{
    print_window = (prints.on && !prints.sheltered) ? SNOW_PRINT_WINDOW_ON : SNOW_PRINT_WINDOW_OFF;
}

void snow_footprints_shelter(bool sheltered)
{
    prints.sheltered = sheltered;
    set_window();
}

void snow_footprints_level_start(void)
{
    snow_footprints_apply(false, 0.0f, 0.0f);
}

void snow_footprints_apply(bool wanted, float cover, float settle)
{
    bool ready = snow_print_ground_ready(cover, settle);
    bool on = wanted && ready;

    if (!prints.placed) {
        return;
    }
    if (on == prints.on) {
        note_waiting(wanted && !ready, cover, settle);
        return;
    }
    if (!write_numbers(on)) {
        log_error("footprints: the print life or the polygon cap did not hold the value expected, "
                  "so the prints stay as they were");
        return;
    }
    prints.on = on;
    set_window();
    if (!on) {
        log_info("footprints off: the wet test, the 4 second print life and the cap of 2 are as "
                 "the game shipped them");
        note_waiting(wanted && !ready, cover, settle);
        return;
    }
    prints.waiting = false;
    prints.reported = false;
    log_info("footprints on: every step on a floor that is not water prints, a print lasts 14 "
             "seconds and a polygon keeps up to 6");
    if (!prints.warned_decals && GetModuleHandleA("decal_fix.dll") == NULL) {
        prints.warned_decals = true;
        log_warning("footprints: decal_fix.dll is not loaded, and without it a Direct3D 9 "
                    "translation layer such as dxwrapper draws no prints at all");
    }
}

void snow_footprints_frame(void)
{
    uint32_t freed;

    if (!prints.on) {
        return;
    }
    freed = print_pool_sweep(prints.pool, PRINT_POOL_SLOTS, PRINT_POOL_STRIDE);
    if (freed > 0u && !prints.reported) {
        prints.reported = true;
        log_info("footprints: freed %u print pool slots the engine had forgotten; this is said "
                 "once each time the switch goes on", (unsigned)freed);
    }
}
