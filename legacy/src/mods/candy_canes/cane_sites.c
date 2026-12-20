/* cane_sites.c: see cane_sites.h.
 *
 * Every pattern below was counted against the retail image and matches exactly once; the address
 * quoted with each is where it matched there. Absolute operands and call displacements are masked
 * and the one cell is read back and held to lie inside the image.
 */
#include "cane_sites.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/patch.h"
#include "common/signature.h"

#include <stddef.h>
#include <stdint.h>

#define X 0x00   /* a masked byte in the patterns below */

/* --- 0x00439AB6  halo_draw(object, slot) --------------------------------------------------------
 *   55 8B EC 81 EC A4 01 00 00     push ebp / mov ebp,esp / sub esp,0x1A4
 *   56 57 8B 45 0C 6B C0 1C        the slot, 0x1C bytes each
 *   05 <pool> 89 85 EC FE FF FF    its record                               (+0x12) */
static const uint8_t SIG_HALO[] = {
    0x55, 0x8B, 0xEC, 0x81, 0xEC, 0xA4, 0x01, 0x00, 0x00, 0x56, 0x57, 0x8B, 0x45, 0x0C, 0x6B,
    0xC0, 0x1C, 0x05, X, X, X, X, 0x89, 0x85, 0xEC, 0xFE, 0xFF, 0xFF
};
static const uint8_t MSK_HALO[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_HALO == sizeof MSK_HALO, "mask length");
#define HALO_POOL 0x12u

/* --- 0x00449C53  Plr_TickBladeLight puts the light back -----------------------------------------
 *   81 C2 18 02 00 00 52           the light in the player's record
 *   6A 00 A1 <level> 50            pool 0, the level
 *   E8 <rel32> 83 C4 0C            baplight_applyLight                      (+0x0F)
 *   8B E5 5D C3 */
static const uint8_t SIG_LIGHT[] = {
    0x81, 0xC2, 0x18, 0x02, 0x00, 0x00, 0x52, 0x6A, 0x00, 0xA1, X, X, X, X, 0x50, 0xE8, X, X, X,
    X, 0x83, 0xC4, 0x0C, 0x8B, 0xE5, 0x5D, 0xC3
};
static const uint8_t MSK_LIGHT[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0,
    0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_LIGHT == sizeof MSK_LIGHT, "mask length");
#define LIGHT_CALL 0x0Fu

#undef X

enum {
    SITE_HALO,
    SITE_LIGHT,
    SITE_COUNT
};

static signature_t sites[SITE_COUNT] = {
    SIGNATURE_ENTRY_DETOUR_MASKED("halo_draw", SIG_HALO, MSK_HALO, HALO_DRAW_PROLOGUE),
    SIGNATURE_ENTRY_MASKED("blade light call", SIG_LIGHT, MSK_LIGHT)
};

bool cane_sites_resolve(cane_sites_t *out)
{
    uint32_t halos = 0;

    if (signature_resolve_table(sites, SITE_COUNT) != SITE_COUNT ||
        !memory_read_image_cell(sites[SITE_HALO].address + HALO_POOL, HALO_SLOTS * HALO_SIZE,
                                &halos) ||
        !patch_read_call_target(sites[SITE_LIGHT].address + LIGHT_CALL, &out->apply_light)) {
        log_warning("a routine, a call or a cell did not resolve (see the lines above)");
        return false;
    }
    out->halo_draw  = sites[SITE_HALO].address;
    out->halos      = halos;
    out->light_call = sites[SITE_LIGHT].address + LIGHT_CALL;
    return true;
}
