/* ball_sites.c: see ball_sites.h.
 *
 * Every pattern below was counted against the retail image and matches exactly once; the address
 * quoted with each is where it matched there. Absolute operands and call displacements are masked
 * and the two cells are read back and held to lie inside the image.
 */
#include "ball_sites.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/patch.h"
#include "common/signature.h"

#include <stddef.h>
#include <stdint.h>

#define X 0x00   /* a masked byte in the patterns below */

/* --- 0x004535AF  shot_ends(shot, code, other) -------------------------------------------------
 *   55 8B EC 83 EC 50              push ebp / mov ebp,esp / sub esp,0x50
 *   C7 45 F4 00 00 00 00           a local cleared
 *   8B 45 08 8B 88 A0 00 00 00     mov eax,[shot] / mov ecx,[eax+0xA0]   its body
 *   D9 81 B8 00 00 00              fld [ecx+0xB8]                        the body's radius */
static const uint8_t SIG_SHOT_ENDS[] = {
    0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x50, 0xC7, 0x45, 0xF4, 0x00, 0x00, 0x00, 0x00,
    0x8B, 0x45, 0x08, 0x8B, 0x88, 0xA0, 0x00, 0x00, 0x00, 0xD9, 0x81, 0xB8, 0x00, 0x00, 0x00
};

/* --- 0x0042457D  emitter_spawnBuiltin(name, x, y, z, template) --------------------------------
 *   55 8B EC 83 EC 08              push ebp / mov ebp,esp / sub esp,8
 *   E8 <rel32> 89 45 FC            a scratch template
 *   8B 45 18 50 8B 4D FC 51 E8     filled from the template number */
static const uint8_t SIG_EMITTER_SPAWN[] = {
    0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0xE8, X, X, X, X, 0x89, 0x45, 0xFC,
    0x8B, 0x45, 0x18, 0x50, 0x8B, 0x4D, 0xFC, 0x51, 0xE8
};
static const uint8_t MSK_EMITTER_SPAWN[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_EMITTER_SPAWN == sizeof MSK_EMITTER_SPAWN, "mask length");

/* --- 0x00456E8B  fx_scorch(at, direction, size, type) ------------------------------------------
 *   55 8B EC 83 EC 6C              push ebp / mov ebp,esp / sub esp,0x6C
 *   8B 45 0C 8B 08 89 4D E8        the direction copied to a local, three words
 *   8B 50 04 89 55 EC 8B 40 08 89 45 F0
 * decal_fix edits places further in; none of its patterns reaches the six bytes a detour takes. */
static const uint8_t SIG_SCORCH[] = {
    0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x6C, 0x8B, 0x45, 0x0C, 0x8B, 0x08, 0x89, 0x4D, 0xE8,
    0x8B, 0x50, 0x04, 0x89, 0x55, 0xEC, 0x8B, 0x40, 0x08, 0x89, 0x45, 0xF0
};

/* --- 0x00453256  shot_streak(mode, at) ----------------------------------------------------------
 *   55 8B EC 51                    push ebp / mov ebp,esp / push ecx
 *   83 3D <lights on> 00           nothing when the streak lights are off
 *   75 05 E9 <rel32>
 *   8B 45 0C 8B 08 89 0D           the position into the light record */
static const uint8_t SIG_STREAK[] = {
    0x55, 0x8B, 0xEC, 0x51, 0x83, 0x3D, X, X, X, X, 0x00, 0x75, 0x05, 0xE9, X, X, X, X,
    0x8B, 0x45, 0x0C, 0x8B, 0x08, 0x89, 0x0D
};
static const uint8_t MSK_STREAK[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_STREAK == sizeof MSK_STREAK, "mask length");

/* --- 0x004524E7  shot_updateAll starts its walk of the active shots -----------------------------
 *   A1 <head> 89 45 F4 EB 06       shot = head                              (+0x01)
 *   8B 4D F8 89 4D F4              shot = next
 *   83 7D F4 00 0F 84 <rel32>      until there is none
 *   8B 55 F4 8B 02 89 45 F8        next = [shot+0]
 *   8B 4D F4 8B 91 84 00 00 00     the shot's flags */
static const uint8_t SIG_ACTIVE[] = {
    0xA1, X, X, X, X, 0x89, 0x45, 0xF4, 0xEB, 0x06, 0x8B, 0x4D, 0xF8, 0x89, 0x4D, 0xF4,
    0x83, 0x7D, 0xF4, 0x00, 0x0F, 0x84, X, X, X, X, 0x8B, 0x55, 0xF4, 0x8B, 0x02,
    0x89, 0x45, 0xF8, 0x8B, 0x4D, 0xF4, 0x8B, 0x91, 0x84, 0x00, 0x00, 0x00
};
static const uint8_t MSK_ACTIVE[] = {
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_ACTIVE == sizeof MSK_ACTIVE, "mask length");
#define ACTIVE_HEAD 0x01u

/* --- 0x00453C96  shot_impact plays its sound ----------------------------------------------------
 *   68 24 18 00 00                 the flags
 *   8D 55 E8 52 8D 45 D4 50        the place and the handle
 *   8B 4D F4 8B 14 8D <table> 52   the name, by the number of the sound
 *   6A 00 E8 <rel32> 83 C4 14      bapsound_playByName                      (+0x1A) */
static const uint8_t SIG_SOUND[] = {
    0x68, 0x24, 0x18, 0x00, 0x00, 0x8D, 0x55, 0xE8, 0x52, 0x8D, 0x45, 0xD4, 0x50,
    0x8B, 0x4D, 0xF4, 0x8B, 0x14, 0x8D, X, X, X, X, 0x52, 0x6A, 0x00, 0xE8, X, X, X, X,
    0x83, 0xC4, 0x14
};
static const uint8_t MSK_SOUND[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_SOUND == sizeof MSK_SOUND, "mask length");
#define SOUND_CALL 0x1Au

/* --- 0x00455E6C  the detonator's handler plays its clank ----------------------------------------
 *   68 24 0A 00 00 8B 4D 08        the flags
 *   83 C1 20 51 6A 00              the shot's place, no handle
 *   8B 15 <name> 52 6A 00          the name
 *   E8 <rel32> 83 C4 14            bapsound_playByName                      (+0x17) */
static const uint8_t SIG_BOUNCE[] = {
    0x68, 0x24, 0x0A, 0x00, 0x00, 0x8B, 0x4D, 0x08, 0x83, 0xC1, 0x20, 0x51, 0x6A, 0x00,
    0x8B, 0x15, X, X, X, X, 0x52, 0x6A, 0x00, 0xE8, X, X, X, X, 0x83, 0xC4, 0x14
};
static const uint8_t MSK_BOUNCE[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_BOUNCE == sizeof MSK_BOUNCE, "mask length");
#define BOUNCE_CALL 0x17u

/* --- 0x004560CB  shot_energyBallDetonate(shot) --------------------------------------------------
 *   55 8B EC 83 EC 14              push ebp / mov ebp,esp / sub esp,0x14
 *   8B 45 08 8B 88 84 00 00 00     the shot's flags
 *   81 E1 00 00 02 00 85 C9 74 05 E9   nothing when it has gone off */
static const uint8_t SIG_GUNGAN[] = {
    0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x14, 0x8B, 0x45, 0x08, 0x8B, 0x88, 0x84, 0x00, 0x00, 0x00,
    0x81, 0xE1, 0x00, 0x00, 0x02, 0x00, 0x85, 0xC9, 0x74, 0x05, 0xE9
};

/* --- 0x00456331  and plays its sound ------------------------------------------------------------
 *   68 24 10 00 00 8B 45 08        the flags
 *   83 C0 20 50 6A 00              the shot's place, no handle
 *   8B 0D <name> 51 6A 00          the name
 *   E8 <rel32> 83 C4 14            bapsound_playByName                      (+0x17) */
static const uint8_t SIG_GUNGAN_SOUND[] = {
    0x68, 0x24, 0x10, 0x00, 0x00, 0x8B, 0x45, 0x08, 0x83, 0xC0, 0x20, 0x50, 0x6A, 0x00, 0x8B,
    0x0D, X, X, X, X, 0x51, 0x6A, 0x00, 0xE8, X, X, X, X, 0x83, 0xC4, 0x14
};
static const uint8_t MSK_GUNGAN_SOUND[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_GUNGAN_SOUND == sizeof MSK_GUNGAN_SOUND, "mask length");
#define GUNGAN_SOUND_CALL 0x17u

/* --- 0x00456200  and hangs two arcs on a victim, the same thirty nine bytes twice ---------------
 *   6A 00 68 FF 80 00 B4           no hurt, the blue
 *   68 00 00 80 40 68 00 00 A0 40  4 wide, 5 seconds
 *   8B 55 08 8B 82 A0 00 00 00 50  from the ball's body
 *   8B 4D F8 51 E8 <rel32> 83 C4 18   to the victim, fxzappo_create         (+0x1F, +0x46) */
static const uint8_t SIG_ARCS[] = {
    0x6A, 0x00, 0x68, 0xFF, 0x80, 0x00, 0xB4, 0x68, 0x00, 0x00, 0x80, 0x40, 0x68, 0x00, 0x00,
    0xA0, 0x40, 0x8B, 0x55, 0x08, 0x8B, 0x82, 0xA0, 0x00, 0x00, 0x00, 0x50, 0x8B, 0x4D, 0xF8,
    0x51, 0xE8, X, X, X, X, 0x83, 0xC4, 0x18, 0x6A, 0x00, 0x68, 0xFF, 0x80, 0x00, 0xB4, 0x68,
    0x00, 0x00, 0x80, 0x40, 0x68, 0x00, 0x00, 0xA0, 0x40, 0x8B, 0x55, 0x08, 0x8B, 0x82, 0xA0,
    0x00, 0x00, 0x00, 0x50, 0x8B, 0x4D, 0xF8, 0x51, 0xE8, X, X, X, X, 0x83, 0xC4, 0x18
};
static const uint8_t MSK_ARCS[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_ARCS == sizeof MSK_ARCS, "mask length");
#define ARC_CALL_FIRST  0x1Fu
#define ARC_CALL_SECOND 0x46u

/* --- 0x004597FE  status_drawHud draws the weapon picture ----------------------------------------
 *   A1 <status> 8B 48 08           the weapon in the hand                   (+0x01)
 *   8B 14 8D <pictures> 52         its picture
 *   E8 <rel32> 83 C4 1C            texture_drawSprite                       (+0x10) */
static const uint8_t SIG_ICON[] = {
    0xA1, X, X, X, X, 0x8B, 0x48, 0x08, 0x8B, 0x14, 0x8D, X, X, X, X, 0x52, 0xE8, X, X, X, X,
    0x83, 0xC4, 0x1C
};
static const uint8_t MSK_ICON[] = {
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_ICON == sizeof MSK_ICON, "mask length");
#define ICON_STATUS 0x01u
#define ICON_CALL   0x10u

/* --- 0x0042983C  the end of texture_drawSprite --------------------------------------------------
 *   8B 4D F8 51 E8 <rel32> 83 C4 04    the picture is bound
 *   6A 00 6A 04 8D 95 78 FF FF FF 52   four vertices, no clipping
 *   E8 <rel32> 83 C4 0C 8B E5 5D C3    drawNGon                             (+0x17) */
static const uint8_t SIG_QUAD[] = {
    0x8B, 0x4D, 0xF8, 0x51, 0xE8, X, X, X, X, 0x83, 0xC4, 0x04, 0x6A, 0x00, 0x6A, 0x04,
    0x8D, 0x95, 0x78, 0xFF, 0xFF, 0xFF, 0x52, 0xE8, X, X, X, X, 0x83, 0xC4, 0x0C,
    0x8B, 0xE5, 0x5D, 0xC3
};
static const uint8_t MSK_QUAD[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_QUAD == sizeof MSK_QUAD, "mask length");
#define QUAD_CALL 0x17u

#undef X

enum {
    SITE_SHOT_ENDS,
    SITE_EMITTER_SPAWN,
    SITE_SCORCH,
    SITE_STREAK,
    SITE_ACTIVE,
    SITE_SOUND,
    SITE_BOUNCE,
    SITE_GUNGAN,
    SITE_GUNGAN_SOUND,
    SITE_ARCS,
    SITE_ICON,
    SITE_QUAD,
    SITE_COUNT
};

static signature_t sites[SITE_COUNT] = {
    SIGNATURE_ENTRY_DETOUR("shot_ends", SIG_SHOT_ENDS, SHOT_ENDS_PROLOGUE),
    SIGNATURE_ENTRY_DETOUR_MASKED("emitter_spawnBuiltin", SIG_EMITTER_SPAWN, MSK_EMITTER_SPAWN,
                                  EMITTER_SPAWN_PROLOGUE),
    SIGNATURE_ENTRY_DETOUR("fx_scorch", SIG_SCORCH, SCORCH_PROLOGUE),
    SIGNATURE_ENTRY_DETOUR_MASKED("shot_streak", SIG_STREAK, MSK_STREAK, STREAK_PROLOGUE),
    SIGNATURE_ENTRY_MASKED("active shot list", SIG_ACTIVE, MSK_ACTIVE),
    SIGNATURE_ENTRY_MASKED("impact sound call", SIG_SOUND, MSK_SOUND),
    SIGNATURE_ENTRY_MASKED("bounce sound call", SIG_BOUNCE, MSK_BOUNCE),
    SIGNATURE_ENTRY_DETOUR("shot_energyBallDetonate", SIG_GUNGAN, GUNGAN_BLAST_PROLOGUE),
    SIGNATURE_ENTRY_MASKED("energy ball sound call", SIG_GUNGAN_SOUND, MSK_GUNGAN_SOUND),
    SIGNATURE_ENTRY_MASKED("energy ball arcs", SIG_ARCS, MSK_ARCS),
    SIGNATURE_ENTRY_MASKED("weapon picture call", SIG_ICON, MSK_ICON),
    SIGNATURE_ENTRY_MASKED("sprite polygon call", SIG_QUAD, MSK_QUAD)
};

/* The address of a call inside a matched site, and where it goes. */
static bool call_at(int site, uint32_t offset, uintptr_t *call, uintptr_t *target)
{
    *call = sites[site].address + offset;
    return patch_read_call_target(*call, target);
}

bool ball_sites_resolve(ball_sites_t *out)
{
    uint32_t  head = 0;
    uint32_t  status = 0;
    uintptr_t bounce_goes = 0;
    uintptr_t gungan_goes = 0;
    uintptr_t second_arc = 0;

    if (signature_resolve_table(sites, SITE_COUNT) != SITE_COUNT ||
        !memory_read_image_cell(sites[SITE_ACTIVE].address + ACTIVE_HEAD, sizeof(uint32_t),
                                &head) ||
        !memory_read_image_cell(sites[SITE_ICON].address + ICON_STATUS, sizeof(uint32_t),
                                &status) ||
        !call_at(SITE_SOUND, SOUND_CALL, &out->sound_call, &out->play_by_name) ||
        !call_at(SITE_BOUNCE, BOUNCE_CALL, &out->bounce_call, &bounce_goes) ||
        bounce_goes != out->play_by_name ||
        !call_at(SITE_GUNGAN_SOUND, GUNGAN_SOUND_CALL, &out->gungan_sound, &gungan_goes) ||
        gungan_goes != out->play_by_name ||
        !call_at(SITE_ARCS, ARC_CALL_FIRST, &out->arc_call[0], &out->arc) ||
        !call_at(SITE_ARCS, ARC_CALL_SECOND, &out->arc_call[1], &second_arc) ||
        second_arc != out->arc ||
        !call_at(SITE_ICON, ICON_CALL, &out->icon_call, &out->sprite) ||
        !call_at(SITE_QUAD, QUAD_CALL, &out->quad_call, &out->quad)) {
        log_warning("a routine, a call or a cell did not resolve (see the lines above)");
        return false;
    }
    out->shot_ends     = sites[SITE_SHOT_ENDS].address;
    out->emitter_spawn = sites[SITE_EMITTER_SPAWN].address;
    out->scorch        = sites[SITE_SCORCH].address;
    out->gungan_blast  = sites[SITE_GUNGAN].address;
    out->streak        = sites[SITE_STREAK].address;
    out->active_shots  = (const volatile uint32_t *)(uintptr_t)head;
    out->status        = (const volatile uint32_t *)(uintptr_t)status;
    return true;
}
