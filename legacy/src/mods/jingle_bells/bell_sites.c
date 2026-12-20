/* bell_sites.c: see bell_sites.h.
 *
 * Every pattern below was counted against the retail image and matches exactly once; the address
 * quoted with each is where it matched there. Absolute operands and call displacements are masked
 * and the one cell is read back and held to lie inside the image.
 */
#include "bell_sites.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/signature.h"

#include <stddef.h>

#define X 0x00   /* a masked byte in the patterns below */

/* --- 0x0044E858  Plr_StartSwing(row) ------------------------------------------------------------
 *   55 8B EC A1 <player>           push ebp / mov ebp,esp / mov eax,[player]
 *   8B 4D 08 89 88 A8 01 00 00     the row kept in the record
 *   8B 55 08 C1 E2 05              0x20 bytes a row
 *   8B 82 <table> 50               the row's node
 *   8B 0D <player> 8B 51 0C 52 E8  its object                               (+0x20)
 * The cell is read past the eight bytes a detour takes, where another DLL may stand already. */
static const uint8_t SIG_SWING[] = {
    0x55, 0x8B, 0xEC, 0xA1, X, X, X, X, 0x8B, 0x4D, 0x08, 0x89, 0x88, 0xA8, 0x01, 0x00, 0x00,
    0x8B, 0x55, 0x08, 0xC1, 0xE2, 0x05, 0x8B, 0x82, X, X, X, X, 0x50, 0x8B, 0x0D, X, X, X, X,
    0x8B, 0x51, 0x0C, 0x52, 0xE8
};
static const uint8_t MSK_SWING[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_SWING == sizeof MSK_SWING, "mask length");
#define SWING_PLAYER 0x20u

/* --- 0x00448894  Plr_PickUp(kind, object) -------------------------------------------------------
 *   55 8B EC 83 EC 0C              push ebp / mov ebp,esp / sub esp,0xC
 *   8B 45 0C 8B 08 83 E1 08        the object's taken flag
 *   85 C9 74 05 E9 <rel32>         nothing for one that is taken
 *   83 7D 08 0D 72 10              the kind */
static const uint8_t SIG_PICK_UP[] = {
    0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x0C, 0x8B, 0x45, 0x0C, 0x8B, 0x08, 0x83, 0xE1, 0x08, 0x85,
    0xC9, 0x74, 0x05, 0xE9, X, X, X, X, 0x83, 0x7D, 0x08, 0x0D, 0x72, 0x10
};
static const uint8_t MSK_PICK_UP[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_PICK_UP == sizeof MSK_PICK_UP, "mask length");

#undef X

enum {
    SITE_SWING,
    SITE_PICK_UP,
    SITE_COUNT
};

static signature_t sites[SITE_COUNT] = {
    SIGNATURE_ENTRY_DETOUR_MASKED("Plr_StartSwing", SIG_SWING, MSK_SWING, START_SWING_PROLOGUE),
    SIGNATURE_ENTRY_DETOUR_MASKED("Plr_PickUp", SIG_PICK_UP, MSK_PICK_UP, PICK_UP_PROLOGUE)
};

bool bell_sites_resolve(bell_sites_t *out)
{
    uint32_t player = 0;

    if (signature_resolve_table(sites, SITE_COUNT) != SITE_COUNT ||
        !memory_read_image_cell(sites[SITE_SWING].address + SWING_PLAYER, sizeof(uint32_t),
                                &player)) {
        log_warning("a routine or a cell did not resolve (see the lines above)");
        return false;
    }
    out->start_swing = sites[SITE_SWING].address;
    out->pick_up     = sites[SITE_PICK_UP].address;
    out->player      = (const volatile uint32_t *)(uintptr_t)player;
    return true;
}
