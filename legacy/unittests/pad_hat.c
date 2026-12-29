/* pad_hat.c: the flags the game asks the pad with, and the two places they are corrected in.
 *
 * The site is a copy of the instruction with its operand pointed at a cell of this program, so
 * the same writes the fix makes are made here. Whether Wine then fills the hat in is Wine's
 * business and cannot be asked from a Windows test; its source and the report in issue 59 are
 * the evidence for that.
 */
#include "unittest.h"

#include "pad_hat.h"

#include "common/host_image.h"

#include <windows.h>
#include <mmsystem.h>

#include <string.h>

#define SHIPPED   0x680u
#define WITH_AXES 0x68Fu

static uint32_t flags_cell;
static uint8_t  site[10] = { 0xC7, 0x05, 0, 0, 0, 0, 0x80, 0x06, 0x00, 0x00 };

static uint32_t immediate(void)
{
    uint32_t value;

    memcpy(&value, site + 6, sizeof value);
    return value;
}

static void set_site(uint32_t cell, uint32_t value)
{
    memcpy(site + 2, &cell, sizeof cell);
    memcpy(site + 6, &value, sizeof value);
}

int main(void)
{
    const uint32_t cell = (uint32_t)(uintptr_t)&flags_cell;

    ut_section("which words change");
    ut_check(pad_hat_flags(SHIPPED) == (SHIPPED | JOY_RETURNPOV),
             "the word the game ships with gains the one flag");
    ut_check(pad_hat_flags(WITH_AXES) == 0x6CFu, "and so does the word with four axes in it");
    ut_check(pad_hat_flags(0x6CFu) == 0x6CFu, "a word that has the flag keeps its value");
    ut_check(pad_hat_flags(0u) == 0u && pad_hat_flags(JOY_RETURNBUTTONS) == JOY_RETURNBUTTONS,
             "a word that never asked for the hat is not made to");

    ut_section("the instruction and the cell");
    ut_check(host_image_resolve(), "this program's own image resolves");

    set_site(cell, SHIPPED);
    flags_cell = 0u;
    ut_check(pad_hat_repair_at((uintptr_t)site) && immediate() == 0x6C0u && flags_cell == 0u,
             "before the first reset the instruction changes and the empty cell is left alone");

    set_site(cell, SHIPPED);
    flags_cell = WITH_AXES;
    ut_check(pad_hat_repair_at((uintptr_t)site) && immediate() == 0x6C0u && flags_cell == 0x6CFu,
             "after a reset the live word changes too and keeps its axes");
    ut_check(pad_hat_repair_at((uintptr_t)site) && immediate() == 0x6C0u && flags_cell == 0x6CFu,
             "a second run changes nothing");

    ut_section("what is refused");
    set_site(cell, 0x401u);
    flags_cell = WITH_AXES;
    ut_check(!pad_hat_repair_at((uintptr_t)site) && immediate() == 0x401u
                 && flags_cell == WITH_AXES,
             "an instruction that sets some other word is not written, and neither is its cell");
    set_site(0x10u, SHIPPED);
    ut_check(!pad_hat_repair_at((uintptr_t)site) && immediate() == SHIPPED,
             "an operand that names no cell of the image refuses before the instruction changes");

    ut_section("on Windows");
    ut_check(GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") != NULL
                 || !pad_hat_install(),
             "nothing is installed");

    return ut_summary("pad_hat");
}
