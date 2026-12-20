/* snow_sites.c: see snow_sites.h.
 *
 * Every pattern below was counted against the retail image and matches exactly once; the address
 * quoted with each is where it matched there. Absolute operands and call displacements are masked
 * and read back, so a relocated image and a build with other cells still resolve, and every cell
 * read out of an operand is held to lie inside the image. Where one cell is named by more than
 * one operand, all of them have to agree.
 */
#include "snow_sites.h"

#include "common/level_clock.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/patch.h"
#include "common/signature.h"
#include "common/world_draw.h"
#include "common/world_project.h"

#include <stddef.h>
#include <stdint.h>

#define X 0x00   /* a masked byte in the patterns below */

/* --- 0x0040683F  bapdraw_submitGathered's one call to bapvrt_submitWorld --------------------
 *   50                 push eax                count of entries
 *   A1 <cell>          mov eax,[rdCamera_pCurCamera]
 *   83 C0 08           add eax,8               the camera's twelve float transform
 *   50 51              push eax / push ecx     the world
 *   E8 <rel32>         call bapvrt_submitWorld (0x0041B070), cdecl, three arguments
 *   83 C4 0C A3        add esp,0xC / mov [result],eax
 * An E8 sweep of the image finds this the only call to 0x0041B070. */
static const uint8_t SIG_SUBMIT[] = {
    0x50, 0xA1, X, X, X, X, 0x83, 0xC0, 0x08, 0x50, 0x51, 0xE8, X, X, X, X,
    0x83, 0xC4, 0x0C, 0xA3
};
static const uint8_t MSK_SUBMIT[] = {
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0xFF, 0xFF
};
#define SUBMIT_CALL 0x0Bu
SIGNATURE_REDIRECTED_CALL(SIG_SUBMIT, SUBMIT_CALL);

/* --- 0x0041B94C  the opaque world face, drawn immediately inside bapvrt_submitWorld -----------
 *   8B 44 24 5C F6 C4 40 74 0C          the face's flags; 0x4000 drops the fog bit
 *   8B 15 <cell> 83 E2 BF 52 EB 06      push [world state] & ~0x40         (+0x0B)
 *   A1 <cell> 50                        push [world state]                 (+0x16)
 *   E8 <rel32>                          call applyRenderStateDelta          (+0x1B)
 *   8A 44 24 44 83 C4 04 A8 20 74 18    a face with decals on it:
 *   8B 4C 24 14 6A 00 8D 94 24 64 03 00 00 51 52
 *   53 E8 <rel32> 83 C4 10              push ebx, the face / call bapvrt_drawPolyDecals (+0x3B)
 *   8B 44 24 14 8D 8C 24 60 03 00 00    the clip word / the face's transformed vertices
 *   50 57 51 E8 <rel32>                 call drawNGon(vertices, count, clip) (+0x51)
 *   83 C4 0C EB 7C
 * ebx holds the face record across the whole stretch; the decal call pushes it at 0x0041B986.
 * The image holds a second copy of this call at 0x0041C33E, in a function at 0x0041BAF0 that an
 * E8 sweep and a search for its address as data find nothing to reach. */
static const uint8_t SIG_FACE[] = {
    0x8B, 0x44, 0x24, 0x5C, 0xF6, 0xC4, 0x40, 0x74, 0x0C, 0x8B, 0x15, X, X, X, X,
    0x83, 0xE2, 0xBF, 0x52, 0xEB, 0x06, 0xA1, X, X, X, X, 0x50, 0xE8, X, X, X, X,
    0x8A, 0x44, 0x24, 0x44, 0x83, 0xC4, 0x04, 0xA8, 0x20, 0x74, 0x18, 0x8B, 0x4C, 0x24, 0x14,
    0x6A, 0x00, 0x8D, 0x94, 0x24, 0x64, 0x03, 0x00, 0x00, 0x51, 0x52, 0x53, 0xE8, X, X, X, X,
    0x83, 0xC4, 0x10, 0x8B, 0x44, 0x24, 0x14, 0x8D, 0x8C, 0x24, 0x60, 0x03, 0x00, 0x00,
    0x50, 0x57, 0x51, 0xE8, X, X, X, X, 0x83, 0xC4, 0x0C, 0xEB, 0x7C
};
static const uint8_t MSK_FACE[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
#define FACE_STATE_FOGLESS 0x0Bu
#define FACE_STATE_FOGGED  0x16u
#define FACE_APPLY_CALL    0x1Bu
#define FACE_CALL          0x51u
SIGNATURE_REDIRECTED_CALL(SIG_FACE, FACE_CALL);

#undef X

_Static_assert(sizeof SIG_SUBMIT == sizeof MSK_SUBMIT, "mask length");
_Static_assert(sizeof SIG_FACE == 91u && sizeof MSK_FACE == 91u, "mask length");

enum {
    SITE_SUBMIT,
    SITE_FACE,
    SITE_COUNT
};

static signature_t sites[SITE_COUNT] = {
    SIGNATURE_ENTRY_MASKED("world submission call", SIG_SUBMIT, MSK_SUBMIT),
    SIGNATURE_ENTRY_MASKED("opaque world face call", SIG_FACE, MSK_FACE)
};

/* The engine cell an operand names, or 0 when the site did not resolve or the cell is not
 * `size` bytes inside the image. */
static uintptr_t cell_at(int site, uint32_t offset, size_t size)
{
    uint32_t cell = 0;

    if (sites[site].address == 0 ||
        !memory_read_image_cell(sites[site].address + offset, size, &cell)) {
        return 0;
    }
    return (uintptr_t)cell;
}

/* Where a matched call goes, or 0. */
static uintptr_t target_of(int site, uint32_t offset)
{
    uintptr_t target = 0;

    if (sites[site].address == 0 ||
        !patch_read_call_target(sites[site].address + offset, &target)) {
        return 0;
    }
    return target;
}

/* The common draw layer and projection, and the world submission call. The floors and the flakes
 * both need these; the projection's other cells are the flakes' alone. */
static bool resolve_draw(snow_engine_t *out)
{
    bool                      layer = world_draw_resolve();
    const world_projection_t *projection;

    (void)world_project_resolve();
    projection = world_project_cells();
    if (!layer) {
        return false;
    }
    if (sites[SITE_SUBMIT].address == 0 || projection->z_compare == NULL) {
        log_warning("a location the drawing needs did not resolve (see the lines above), so "
                    "nothing is drawn");
        return false;
    }
    out->submit_call   = sites[SITE_SUBMIT].address + SUBMIT_CALL;
    out->submit_target = target_of(SITE_SUBMIT, SUBMIT_CALL);
    out->z_compare     = projection->z_compare;
    return out->submit_call != 0 && out->submit_target != 0 && out->z_compare != NULL;
}

/* The face call has to go to the very function the draw layer was read out of, and the state it
 * applies has to be the world's own word. */
static bool resolve_floors(snow_engine_t *out)
{
    const world_draw_layer_t *layer = world_draw_layer();
    uintptr_t                 target = target_of(SITE_FACE, FACE_CALL);
    uintptr_t                 world = (uintptr_t)layer->world_state;

    if (target == 0 || layer->draw_ngon == 0 || target != layer->draw_ngon ||
        cell_at(SITE_FACE, FACE_STATE_FOGLESS, 4) != world ||
        cell_at(SITE_FACE, FACE_STATE_FOGGED, 4) != world ||
        target_of(SITE_FACE, FACE_APPLY_CALL) != (uintptr_t)layer->apply_state) {
        log_warning("the opaque world face call did not resolve to the face draw and the world "
                    "state word read elsewhere (call target %08X), so floors get no snow",
                    (unsigned)target);
        return false;
    }
    out->face_call   = sites[SITE_FACE].address + FACE_CALL;
    out->face_target = target;
    return true;
}

static bool resolve_flakes(void)
{
    const world_projection_t *p = world_project_cells();
    bool                      clock = level_clock_resolve();

    if (!p->fog_agrees) {
        log_warning("the projection names two different fog cells for one value, so no snow "
                    "falls");
        return false;
    }
    return p->focal != NULL && p->centre_x != NULL && p->centre_y != NULL &&
           p->vertex_fog != NULL && p->fog_near != NULL && p->fog_far != NULL &&
           p->fog_span != NULL && p->fog_peak != NULL && p->clip_left != NULL &&
           p->clip_right != NULL && p->clip_top != NULL && p->clip_bottom != NULL &&
           p->z_scale != NULL && clock;
}

/* A layer address for the log, 0 when the layer did not resolve. */
static unsigned layer_word(uintptr_t address)
{
    return (unsigned)address;
}

void snow_sites_resolve(snow_engine_t *out, bool *draw, bool *floors, bool *flakes)
{
    const world_draw_layer_t *layer;
    const world_draw_layer_t  none = { 0 };

    (void)signature_resolve_table(sites, SITE_COUNT);
    *draw   = resolve_draw(out);
    *floors = *draw && resolve_floors(out);
    *flakes = *draw && resolve_flakes();
    layer   = (world_draw_layer() != NULL) ? world_draw_layer() : &none;
    log_info("submission call %08X -> %08X, state applier %08X, texture bind %08X, device cell "
             "%08X, depth compare cell %08X, world state cell %08X",
             (unsigned)out->submit_call, (unsigned)out->submit_target,
             layer_word((uintptr_t)layer->apply_state),
             layer_word((uintptr_t)layer->bind_texture), layer_word((uintptr_t)layer->device),
             layer_word((uintptr_t)out->z_compare), layer_word((uintptr_t)layer->world_state));
}
