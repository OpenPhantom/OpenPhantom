/* ride_sites.c: see ride_sites.h.
 *
 * Every pattern below was counted against the retail image and matches exactly once; the address
 * quoted with each is where it matched there. Absolute operands and call displacements are masked
 * and each cell is read back and held to lie inside the image. A routine that this DLL or another
 * of ours puts a jump on is also looked for by what comes after its first bytes.
 */
#include "ride_sites.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/signature.h"

#include <stddef.h>

#define X 0x00   /* a masked byte in the patterns below */

/* --- 0x00448297  Plr_RunPhases ------------------------------------------------------------------
 *   55 8B EC 83 EC 08 C7 45 F8 <0> C7 45 FC <0> 8B 45 F8
 *   83 3C 85 <steps> 01 0F 84 <rel32>    the end of the engine's table      (+0x1A)
 *   8B 0D <player> 8B 51 60              the player's record and its mode   (+0x27) */
static const uint8_t SIG_STEPS[] = {
    0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0xC7, 0x45, 0xF8, 0x00, 0x00, 0x00, 0x00, 0xC7, 0x45,
    0xFC, 0x00, 0x00, 0x00, 0x00, 0x8B, 0x45, 0xF8, 0x83, 0x3C, 0x85, X, X, X, X, 0x01, 0x0F,
    0x84, X, X, X, X, 0x8B, 0x0D, X, X, X, X, 0x8B, 0x51, 0x60
};
static const uint8_t MSK_STEPS[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF,
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_STEPS == sizeof MSK_STEPS, "mask length");
#define STEPS_TABLE  0x1Au
#define STEPS_PLAYER 0x27u

/* --- 0x0044CD61  Plr_StandClipSelect ------------------------------------------------------------
 *   55 8B EC 51 6A 00 6A 07 E8 <rel32>   is the run key held
 *   83 C4 08 85 C0 0F 84 <rel32>
 *   A1 <player> 8B 88 54 01 00 00 83 E1 01   and is it forwards */
static const uint8_t SIG_STAND[] = {
    0x55, 0x8B, 0xEC, 0x51, 0x6A, 0x00, 0x6A, 0x07, 0xE8, X, X, X, X, 0x83, 0xC4, 0x08, 0x85,
    0xC0, 0x0F, 0x84, X, X, X, X, 0xA1, X, X, X, X, 0x8B, 0x88, 0x54, 0x01, 0x00, 0x00, 0x83,
    0xE1, 0x01
};
static const uint8_t MSK_STAND[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF
};
_Static_assert(sizeof SIG_STAND == sizeof MSK_STAND, "mask length");

/* --- 0x004479D2  player_save, which looks the mode up in the engine's table ---------------------
 *   55 8B EC 51 A1 <player> 8B 48 64 51 68 <table> E8 <rel32> 83 C4 08
 *   8B 15 <player> 89 82 98 03 00 00
 *   A1 <player> 8B 48 60 51        the mode's list
 *   68 <modes>                     the engine's table of them               (+0x30) */
static const uint8_t SIG_SAVE[] = {
    0x55, 0x8B, 0xEC, 0x51, 0xA1, X, X, X, X, 0x8B, 0x48, 0x64, 0x51, 0x68, X, X, X, X, 0xE8, X,
    X, X, X, 0x83, 0xC4, 0x08, 0x8B, 0x15, X, X, X, X, 0x89, 0x82, 0x98, 0x03, 0x00, 0x00, 0xA1,
    X, X, X, X, 0x8B, 0x48, 0x60, 0x51, 0x68, X, X, X, X
};
static const uint8_t MSK_SAVE[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0,
    0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0
};
_Static_assert(sizeof SIG_SAVE == sizeof MSK_SAVE, "mask length");
#define SAVE_MODES 0x30u

/* --- 0x0046507E  control_readAxis(control) ------------------------------------------------------
 *   The routine for a mouse after it opens the same way. The length of the last jump, over
 *   the whole loop, tells them apart. */
static const uint8_t SIG_AXIS[] = {
    0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x24, 0xC7, 0x45, 0xFC, 0x00, 0x00, 0x00, 0x00, 0xC7, 0x45,
    0xF4, 0x00, 0x00, 0x00, 0x00, 0xEB, 0x09, 0x8B, 0x45, 0xF4, 0x83, 0xC0, 0x01, 0x89, 0x45,
    0xF4, 0x8B, 0x4D, 0x08, 0x69, 0xC9, 0x24, 0x01, 0x00, 0x00, 0x8B, 0x55, 0xF4, 0x3B, 0x91, X,
    X, X, X, 0x0F, 0x83, 0xD5, 0x00, 0x00, 0x00
};
static const uint8_t MSK_AXIS[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0,
    0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_AXIS == sizeof MSK_AXIS, "mask length");

/* --- 0x004653CE  control_isDown(action, held) ---------------------------------------------------
 *   83 7D 0C 00 74 09 8B 45 0C C7 00 <0>   `held` is cleared when there is one */
static const uint8_t SIG_DOWN[] = {
    0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x1C, 0xC7, 0x45, 0xF8, 0x00, 0x00, 0x00, 0x00, 0x83, 0x7D,
    0x0C, 0x00, 0x74, 0x09, 0x8B, 0x45, 0x0C, 0xC7, 0x00, 0x00, 0x00, 0x00, 0x00
};

/* --- 0x0040C1AE  bapmap_probeWall(from, to, up, radius, groups) ---------------------------------
 *   C7 45 F8 <0> C7 45 DC <0> 8B 45 08 8B 08 89 4D EC   the start of the way */
static const uint8_t SIG_WALL[] = {
    0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x2C, 0xC7, 0x45, 0xF8, 0x00, 0x00, 0x00, 0x00, 0xC7, 0x45,
    0xDC, 0x00, 0x00, 0x00, 0x00, 0x8B, 0x45, 0x08, 0x8B, 0x08, 0x89, 0x4D, 0xEC
};

/* --- 0x0040CADB  bapmap_slideAlongFace(from, to, face, least) -----------------------------------
 *   8D 45 CC 50 6A 00 8B 4D 10 51 8B 15 <level> 52 E8 <rel32>   the way the face looks */
static const uint8_t SIG_SLIDE[] = {
    0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x34, 0x8D, 0x45, 0xCC, 0x50, 0x6A, 0x00, 0x8B, 0x4D, 0x10,
    0x51, 0x8B, 0x15, X, X, X, X, 0x52, 0xE8, X, X, X, X, 0x83, 0xC4, 0x10, 0x8B, 0x45, 0x0C,
    0x8B, 0x4D, 0x08, 0xD9, 0x00
};
static const uint8_t MSK_SLIDE[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_SLIDE == sizeof MSK_SLIDE, "mask length");

/* --- 0x0040C464  Plr_HeadClearance(at, groups) --------------------------------------------------
 *   6A 00 8B 45 08 50 8B 0D <level> 51 E8 <rel32>   the faces around the point (+0x0E) */
static const uint8_t SIG_HEAD[] = {
    0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x70, 0x6A, 0x00, 0x8B, 0x45, 0x08, 0x50, 0x8B, 0x0D, X, X, X,
    X, 0x51, 0xE8, X, X, X, X
};
static const uint8_t MSK_HEAD[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0,
    0, 0xFF, 0xFF, 0, 0, 0, 0
};
_Static_assert(sizeof SIG_HEAD == sizeof MSK_HEAD, "mask length");
#define HEAD_LEVEL 0x0Eu

/* --- 0x00418544  bapview_updateCam --------------------------------------------------------------
 *   A1 <chosen> 50 8B 0D <forced> 51 ...   printed first thing          (+0x0A, +0x11) */
static const uint8_t SIG_CAMERA[] = {
    0x55, 0x8B, 0xEC, 0x81, 0xEC, 0x88, 0x00, 0x00, 0x00, 0xA1, X, X, X, X, 0x50, 0x8B, 0x0D, X,
    X, X, X, 0x51, 0x8B, 0x15, X, X, X, X, 0x52, 0xA1, X, X, X, X, 0x50, 0x68, X, X, X, X, 0x6A,
    0x01, 0x6A, 0x00, 0xE8
};
static const uint8_t MSK_CAMERA[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0,
    0, 0, 0, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_CAMERA == sizeof MSK_CAMERA, "mask length");
#define CAMERA_CHOSEN 0x0Au
#define CAMERA_FORCED 0x11u

/* The first bytes of the ones another DLL of ours may have its jump on. */
#define SHORT_PROLOGUE 6u

#undef X

enum {
    SITE_STEPS,
    SITE_STAND,
    SITE_SAVE,
    SITE_AXIS,
    SITE_DOWN,
    SITE_WALL,
    SITE_SLIDE,
    SITE_HEAD,
    SITE_CAMERA,
    SITE_COUNT
};

static signature_t sites[SITE_COUNT] = {
    SIGNATURE_ENTRY_DETOUR_MASKED("Plr_RunPhases", SIG_STEPS, MSK_STEPS, RUN_STEPS_PROLOGUE),
    SIGNATURE_ENTRY_MASKED("Plr_StandClipSelect", SIG_STAND, MSK_STAND),
    SIGNATURE_ENTRY_DETOUR_MASKED("player_save", SIG_SAVE, MSK_SAVE, PLAYER_SAVE_PROLOGUE),
    SIGNATURE_ENTRY_DETOUR_MASKED("control_readAxis", SIG_AXIS, MSK_AXIS, SHORT_PROLOGUE),
    SIGNATURE_ENTRY_DETOUR("control_isDown", SIG_DOWN, SHORT_PROLOGUE),
    SIGNATURE_ENTRY_DETOUR("bapmap_probeWall", SIG_WALL, SHORT_PROLOGUE),
    SIGNATURE_ENTRY_MASKED("bapmap_slideAlongFace", SIG_SLIDE, MSK_SLIDE),
    SIGNATURE_ENTRY_MASKED("Plr_HeadClearance", SIG_HEAD, MSK_HEAD),
    SIGNATURE_ENTRY_DETOUR_MASKED("bapview_updateCam", SIG_CAMERA, MSK_CAMERA,
                                  CAMERA_UPDATE_PROLOGUE)
};

static bool cell(int site, uint32_t operand, size_t size, uint32_t *out)
{
    return memory_read_image_cell(sites[site].address + operand, size, out);
}

bool ride_sites_resolve(ride_sites_t *out)
{
    uint32_t player = 0;
    uint32_t steps = 0;
    uint32_t modes = 0;
    uint32_t level = 0;
    uint32_t forced = 0;
    uint32_t chosen = 0;

    if (signature_resolve_table(sites, SITE_COUNT) != SITE_COUNT ||
        !cell(SITE_STEPS, STEPS_PLAYER, sizeof player, &player) ||
        !cell(SITE_STEPS, STEPS_TABLE, PLAYER_STEPS * sizeof steps, &steps) ||
        !cell(SITE_SAVE, SAVE_MODES, RIDE_MODES * sizeof modes, &modes) ||
        !cell(SITE_HEAD, HEAD_LEVEL, sizeof level, &level) ||
        !cell(SITE_CAMERA, CAMERA_FORCED, sizeof forced, &forced) ||
        !cell(SITE_CAMERA, CAMERA_CHOSEN, sizeof chosen, &chosen)) {
        log_warning("a routine or a cell did not resolve (see the lines above)");
        return false;
    }
    out->run_steps     = sites[SITE_STEPS].address;
    out->save          = sites[SITE_SAVE].address;
    out->camera        = sites[SITE_CAMERA].address;
    out->stand_clip    = (player_step_fn_t)sites[SITE_STAND].address;
    out->read_axis     = (read_axis_fn_t)sites[SITE_AXIS].address;
    out->is_down       = (is_down_fn_t)sites[SITE_DOWN].address;
    out->probe_wall    = (probe_wall_fn_t)sites[SITE_WALL].address;
    out->slide         = (slide_fn_t)sites[SITE_SLIDE].address;
    out->headroom      = (headroom_fn_t)sites[SITE_HEAD].address;
    out->player        = (const volatile uint32_t *)(uintptr_t)player;
    out->steps         = (const volatile uint32_t *)(uintptr_t)steps;
    out->modes         = (const volatile uint32_t *)(uintptr_t)modes;
    out->level         = (const volatile uint32_t *)(uintptr_t)level;
    out->camera_forced = (volatile uint32_t *)(uintptr_t)forced;
    out->camera_chosen = (volatile uint32_t *)(uintptr_t)chosen;
    return true;
}
