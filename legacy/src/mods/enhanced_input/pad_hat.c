/* pad_hat.c: see pad_hat.h. */
#include "pad_hat.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/patch.h"
#include "common/platform.h"
#include "common/signature.h"

#include <windows.h>
#include <mmsystem.h>

/* --- 0x0048D213  inside stdControl_reset ------------------------------------------------------ *
 *   C7 05 <flags> 80 06 00 00   mov  dword ptr [g_joyPollFlags], 0x680
 *   C7 45 FC 00 00 00 00        mov  dword ptr [ebp-4], 0
 *   EB 09                       jmp  +9
 *   8B 45 FC                    mov  eax,[ebp-4]
 *   83 C0 01                    add  eax,1
 *   89 45 FC                    mov  [ebp-4],eax
 *   83 7D FC 09                 cmp  dword ptr [ebp-4], 9      ; the nine axes it switches off
 *
 * The reset runs again whenever the bindings are applied, a new game among them, and each axis in
 * use is ORed into the cell afterwards. So the immediate is what has to change, and the cell only
 * for a reset that ran before this did.
 *
 * The low byte of the immediate is masked, so an executable somebody has already corrected by hand
 * is recognised as such and not reported as a site that is missing. */
static const uint8_t SIG_FLAGS[] = {
    0xC7, 0x05, 0x00, 0x00, 0x00, 0x00, 0x80, 0x06, 0x00, 0x00,
    0xC7, 0x45, 0xFC, 0x00, 0x00, 0x00, 0x00,
    0xEB, 0x09,
    0x8B, 0x45, 0xFC,
    0x83, 0xC0, 0x01,
    0x89, 0x45, 0xFC,
    0x83, 0x7D, 0xFC, 0x09
};
static const uint8_t MSK_FLAGS[] = {
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_FLAGS == sizeof MSK_FLAGS,
               "the hat flags pattern and its mask are different lengths");
#define CELL_AT      2u
#define IMMEDIATE_AT 6u

uint32_t pad_hat_flags(uint32_t flags)
{
    return (flags & JOY_RETURNPOVCTS) != 0 ? flags | JOY_RETURNPOV : flags;
}

/* Writes the word back with the flag added, or leaves it when there is nothing to add. */
static bool repair_word(uintptr_t address)
{
    uint32_t flags;

    if (!memory_read_u32(address, &flags)) {
        return false;
    }
    if (pad_hat_flags(flags) == flags) {
        return true;
    }
    return patch_write_u32(address, pad_hat_flags(flags)) == PATCH_RESULT_OK;
}

bool pad_hat_repair_at(uintptr_t site)
{
    uint32_t cell;
    uint32_t immediate;

    if (!memory_read_image_cell(site + CELL_AT, sizeof(uint32_t), &cell) ||
        !memory_read_u32(site + IMMEDIATE_AT, &immediate) ||
        (immediate & JOY_RETURNPOVCTS) == 0) {
        return false;
    }
    return repair_word(site + IMMEDIATE_AT) && repair_word(cell);
}

bool pad_hat_install(void)
{
    uintptr_t site;

    if (!platform_is_wine()) {
        return false;
    }
    site = signature_find_unique(SIG_FLAGS, MSK_FLAGS, sizeof SIG_FLAGS);
    if (site == 0) {
        log_warning("the flags the game reads the pad with were not found. Under Wine the hat is "
                    "then never filled in and reads as held up, so with a pad connected the "
                    "player may walk forward with nothing touched. JOYENABLE=0 in obi.ini stops "
                    "that by switching the game's own pad reading off");
        return false;
    }
    if (!pad_hat_repair_at(site)) {
        log_warning("the flags the game reads the pad with, at %08X, could not be changed, so "
                    "under Wine the player may walk forward with nothing touched",
                    (unsigned)site);
        return false;
    }
    log_info("running under Wine, so the game now asks for the pad's hat in the way Wine answers. "
             "Without that the hat read as held up and walked the player forward");
    return true;
}
