/* world_draw.c: see world_draw.h.
 *
 * Every pattern below was counted against the retail image and matches exactly once; the address
 * quoted with each is where it matched there. Absolute operands and call displacements are masked
 * and read back, so a relocated image and a build with other cells still resolve, and every cell
 * read out of an operand is held to lie inside the image. Where one cell is named by more than
 * one operand, all of them have to agree.
 */
#include "world_draw.h"

#include "logging.h"
#include "memory.h"
#include "patch.h"
#include "signature.h"

#include <stddef.h>
#include <stdint.h>

#define X 0x00   /* a masked byte in the patterns below */

/* --- 0x0041B09F  bapvrt_submitWorld applies the world's state word first ---------------------
 *   A1 <cell>          mov eax,[world state]   0x9833 with a depth buffer, 0x8033 without,
 *                                              plus 0x40 in a fogged level (0x0041984D-0x0041988D)
 *   BB FF 00 00 00 50 89 7C 24 58 */
static const uint8_t SIG_WORLD_STATE[] = {
    0xA1, X, X, X, X, 0xBB, 0xFF, 0x00, 0x00, 0x00, 0x50, 0x89, 0x7C, 0x24, 0x58
};
static const uint8_t MSK_WORLD_STATE[] = {
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
#define WORLD_STATE_CELL 0x01u

/* --- 0x00487275  drawNGon's debug outline, which names the state and texture machinery ---------
 *   8B 3D <cell>       mov edi,[state shadow]          (+0x02)
 *   8B 2D <cell>       mov ebp,[last texture]          (+0x08), 1 until the first bind
 *   68 00 90 00 00 E8 <rel32>   call applyRenderStateDelta(0x9000)   (+0x11)
 *   83 C4 04 6A 00 E8 <rel32>   call bindTexture(NULL)               (+0x1B)
 *   83 C4 04 53 56 E8 <rel32> 83 C4 08
 *   57 E8 <rel32> 83 C4 04      the state put back                   (+0x2E)
 *   55 E8 <rel32> 83 C4 04      the texture put back                 (+0x37)
 * The pattern starts 0x15 bytes into drawNGon (0x00487260), past any prologue a detour takes. */
static const uint8_t SIG_NGON_STATE[] = {
    0x8B, 0x3D, X, X, X, X, 0x8B, 0x2D, X, X, X, X, 0x68, 0x00, 0x90, 0x00, 0x00,
    0xE8, X, X, X, X, 0x83, 0xC4, 0x04, 0x6A, 0x00, 0xE8, X, X, X, X, 0x83, 0xC4, 0x04,
    0x53, 0x56, 0xE8, X, X, X, X, 0x83, 0xC4, 0x08, 0x57, 0xE8, X, X, X, X, 0x83, 0xC4, 0x04,
    0x55, 0xE8, X, X, X, X, 0x83, 0xC4, 0x04
};
static const uint8_t MSK_NGON_STATE[] = {
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF
};
#define NGON_STATE_FROM_ENTRY 0x15u
#define NGON_SHADOW_CELL      0x02u
#define NGON_TEXTURE_CELL     0x08u
#define NGON_APPLY_CALL       0x11u
#define NGON_BIND_CALL        0x1Bu
#define NGON_APPLY_AGAIN      0x2Eu
#define NGON_BIND_AGAIN       0x37u

/* --- 0x004872B4  drawNGon's gamma copy ---------------------------------------------------------
 *   A1 <cell> 85 C0 74 56      the gamma switch                      (+0x01)
 *   83 FB 40 7F 51 85 DB 7E 48 B8 <buffer> 8B D6 2B D0 8B EB 8D 34 02 8D 78 EE
 *   B9 08 00 00 00 83 C0 20 F3 A5      each vertex copied, eight dwords
 *   33 C9 8A 48 DE 8A 89 <table> 88 48 DE      blue, vertex +0x10    (+0x34)
 *   33 C9 8A 48 DF 8A 89 <table> 88 48 DF      green                 (+0x42)
 *   33 C9 8A 48 E0 4D 8A 89 <table> 88 48 E0   red                   (+0x51)
 *   75 C3
 * The table is applied to the three colour bytes of the diffuse word and never to its alpha. */
static const uint8_t SIG_NGON_GAMMA[] = {
    0xA1, X, X, X, X, 0x85, 0xC0, 0x74, 0x56, 0x83, 0xFB, 0x40, 0x7F, 0x51, 0x85, 0xDB,
    0x7E, 0x48, 0xB8, X, X, X, X, 0x8B, 0xD6, 0x2B, 0xD0, 0x8B, 0xEB, 0x8D, 0x34, 0x02,
    0x8D, 0x78, 0xEE, 0xB9, 0x08, 0x00, 0x00, 0x00, 0x83, 0xC0, 0x20, 0xF3, 0xA5, 0x33, 0xC9,
    0x8A, 0x48, 0xDE, 0x8A, 0x89, X, X, X, X, 0x88, 0x48, 0xDE, 0x33, 0xC9, 0x8A, 0x48, 0xDF,
    0x8A, 0x89, X, X, X, X, 0x88, 0x48, 0xDF, 0x33, 0xC9, 0x8A, 0x48, 0xE0, 0x4D, 0x8A, 0x89,
    X, X, X, X, 0x88, 0x48, 0xE0, 0x75, 0xC3
};
static const uint8_t MSK_NGON_GAMMA[] = {
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
#define GAMMA_SWITCH_CELL 0x01u
#define GAMMA_TABLE_BLUE  0x34u
#define GAMMA_TABLE_GREEN 0x42u
#define GAMMA_TABLE_RED   0x51u
#define GAMMA_TABLE_SIZE  256u

/* --- 0x0048731B  drawNGon's DrawPrimitive ------------------------------------------------------
 *   A1 <cell>          mov eax,[device], the IDirect3DDevice3     (+0x01)
 *   0F 94 C1 8B 10 C1 E1 02 83 C9 18   flags (clip == 0 ? 4 : 0) | 0x18
 *   51 53 56 68 C4 01 00 00 6A 06 50   flags, count, vertices, format 0x1C4, D3DPT_TRIANGLEFAN
 *   FF 52 70           call [edx+0x70], IDirect3DDevice3::DrawPrimitive */
static const uint8_t SIG_DRAW_PRIMITIVE[] = {
    0xA1, X, X, X, X, 0x0F, 0x94, 0xC1, 0x8B, 0x10, 0xC1, 0xE1, 0x02, 0x83, 0xC9, 0x18,
    0x51, 0x53, 0x56, 0x68, 0xC4, 0x01, 0x00, 0x00, 0x6A, 0x06, 0x50, 0xFF, 0x52, 0x70
};
static const uint8_t MSK_DRAW_PRIMITIVE[] = {
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(WORLD_DRAW_PRIMITIVE_SLOT == 0x70u, "the slot is the last byte of the pattern");
#define DEVICE_CELL 0x01u

/* --- 0x00487BBB  the tail of the begin scene wrapper (0x00487BB0) ------------------------------
 *   C7 05 <cell> 00 00 07 00   the blend mask, 0x70000          (+0x02)
 *   C7 05 <cell> 00 00 00 00
 *   C7 05 <cell> 01 00 00 00   in a scene                       (+0x16)
 *   C3 */
static const uint8_t SIG_BEGIN_SCENE[] = {
    0xC7, 0x05, X, X, X, X, 0x00, 0x00, 0x07, 0x00, 0xC7, 0x05, X, X, X, X, 0x00, 0x00,
    0x00, 0x00, 0xC7, 0x05, X, X, X, X, 0x01, 0x00, 0x00, 0x00, 0xC3
};
static const uint8_t MSK_BEGIN_SCENE[] = {
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
#define IN_SCENE_CELL 0x16u

/* --- 0x00487716  the largest DrawPrimitive the device takes, held to 0x800 ---------------------
 *   3D 00 08 00 00 A3 <cell> 72 0A C7 05 <cell> 00 08 00 00     (+0x06, +0x0E) */
static const uint8_t SIG_MAX_VERTICES[] = {
    0x3D, 0x00, 0x08, 0x00, 0x00, 0xA3, X, X, X, X, 0x72, 0x0A, 0xC7, 0x05, X, X, X, X,
    0x00, 0x08, 0x00, 0x00
};
static const uint8_t MSK_MAX_VERTICES[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0xFF, 0xFF
};
#define MAX_VERTICES_CELL  0x06u
#define MAX_VERTICES_AGAIN 0x0Eu

#undef X

_Static_assert(sizeof SIG_WORLD_STATE == sizeof MSK_WORLD_STATE, "mask length");
_Static_assert(sizeof SIG_NGON_STATE == 63u && sizeof MSK_NGON_STATE == 63u, "mask length");
_Static_assert(sizeof SIG_NGON_GAMMA == 90u && sizeof MSK_NGON_GAMMA == 90u, "mask length");
_Static_assert(sizeof SIG_DRAW_PRIMITIVE == sizeof MSK_DRAW_PRIMITIVE, "mask length");
_Static_assert(sizeof SIG_BEGIN_SCENE == sizeof MSK_BEGIN_SCENE, "mask length");
_Static_assert(sizeof SIG_MAX_VERTICES == sizeof MSK_MAX_VERTICES, "mask length");

/* D3DPT_TRIANGLELIST. The engine draws its faces as D3DPT_TRIANGLEFAN (6, at 0x00487333). */
#define PRIMITIVE_TRIANGLE_LIST 4u

/* D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR | D3DFVF_TEX1, the literal every engine draw
 * passes (0x0048732E). */
#define VERTEX_FORMAT 0x1C4u

/* The engine never sends more than this in one call: it holds the device's own limit to 0x800
 * at 0x00487716. Rounded down to whole triangles. */
#define ENGINE_CEILING 0x800u

/* The engine's sentinel in the last texture cell before anything has been bound (the cell's
 * initial value in the image). The binder dereferences what it is handed, so it is never handed
 * back. */
#define TEXTURE_NEVER_BOUND ((void *)(uintptr_t)1u)

typedef long (__stdcall *draw_primitive_fn_t)(void *device, uint32_t type, uint32_t format,
                                              const void *vertices, uint32_t count,
                                              uint32_t flags);

enum {
    SITE_WORLD_STATE,
    SITE_NGON_STATE,
    SITE_NGON_GAMMA,
    SITE_DRAW_PRIMITIVE,
    SITE_BEGIN_SCENE,
    SITE_MAX_VERTICES,
    SITE_COUNT
};

static signature_t sites[SITE_COUNT] = {
    SIGNATURE_ENTRY_MASKED("world state word", SIG_WORLD_STATE, MSK_WORLD_STATE),
    SIGNATURE_ENTRY_MASKED("face draw state", SIG_NGON_STATE, MSK_NGON_STATE),
    SIGNATURE_ENTRY_MASKED("face draw gamma", SIG_NGON_GAMMA, MSK_NGON_GAMMA),
    SIGNATURE_ENTRY_MASKED("face draw device", SIG_DRAW_PRIMITIVE, MSK_DRAW_PRIMITIVE),
    SIGNATURE_ENTRY_MASKED("begin scene", SIG_BEGIN_SCENE, MSK_BEGIN_SCENE),
    SIGNATURE_ENTRY_MASKED("largest draw", SIG_MAX_VERTICES, MSK_MAX_VERTICES)
};

static struct {
    bool               tried;
    bool               resolved;
    world_draw_layer_t layer;
    int32_t            first_error;
} draw;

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

static bool resolve_layer(world_draw_layer_t *out)
{
    uintptr_t apply = target_of(SITE_NGON_STATE, NGON_APPLY_CALL);
    uintptr_t bind = target_of(SITE_NGON_STATE, NGON_BIND_CALL);
    uintptr_t gamma = cell_at(SITE_NGON_GAMMA, GAMMA_TABLE_BLUE, GAMMA_TABLE_SIZE);
    uintptr_t most = cell_at(SITE_MAX_VERTICES, MAX_VERTICES_CELL, sizeof(int32_t));
    int       site;

    for (site = 0; site < SITE_COUNT; ++site) {
        if (sites[site].address == 0) {
            log_warning("a location the drawing needs did not resolve (see the lines above), so "
                        "nothing is drawn");
            return false;
        }
    }
    if (apply == 0 || apply != target_of(SITE_NGON_STATE, NGON_APPLY_AGAIN) ||
        bind == 0 || bind != target_of(SITE_NGON_STATE, NGON_BIND_AGAIN) ||
        gamma != cell_at(SITE_NGON_GAMMA, GAMMA_TABLE_GREEN, GAMMA_TABLE_SIZE) ||
        gamma != cell_at(SITE_NGON_GAMMA, GAMMA_TABLE_RED, GAMMA_TABLE_SIZE) ||
        most != cell_at(SITE_MAX_VERTICES, MAX_VERTICES_AGAIN, sizeof(int32_t))) {
        log_warning("the face draw's own calls or cells do not agree with each other, so "
                    "nothing is drawn");
        return false;
    }
    out->world_state  = (const volatile uint32_t *)cell_at(SITE_WORLD_STATE, WORLD_STATE_CELL, 4);
    out->state_shadow = (const volatile uint32_t *)cell_at(SITE_NGON_STATE, NGON_SHADOW_CELL, 4);
    out->last_texture = (void *const volatile *)cell_at(SITE_NGON_STATE, NGON_TEXTURE_CELL, 4);
    out->apply_state  = (world_apply_state_fn_t)apply;
    out->bind_texture = (world_bind_texture_fn_t)bind;
    out->gamma_on     = (const volatile int32_t *)cell_at(SITE_NGON_GAMMA, GAMMA_SWITCH_CELL, 4);
    out->gamma_table  = (const uint8_t *)gamma;
    out->device       = (void *const volatile *)cell_at(SITE_DRAW_PRIMITIVE, DEVICE_CELL, 4);
    out->in_scene     = (const volatile int32_t *)cell_at(SITE_BEGIN_SCENE, IN_SCENE_CELL, 4);
    out->max_vertices = (const volatile int32_t *)most;
    out->draw_ngon    = sites[SITE_NGON_STATE].address - NGON_STATE_FROM_ENTRY;
    return out->world_state != NULL && out->state_shadow != NULL && out->last_texture != NULL &&
           out->gamma_on != NULL && out->gamma_table != NULL && out->device != NULL &&
           out->in_scene != NULL && out->max_vertices != NULL;
}

bool world_draw_resolve(void)
{
    world_draw_layer_t layer = { 0 };

    if (!draw.tried) {
        draw.tried = true;
        (void)signature_resolve_table(sites, SITE_COUNT);
        draw.resolved = resolve_layer(&layer);
        if (draw.resolved) {
            draw.layer = layer;
        }
    }
    return draw.resolved;
}

const world_draw_layer_t *world_draw_layer(void)
{
    return draw.resolved ? &draw.layer : NULL;
}

bool world_draw_ready(void)
{
    return draw.resolved && *draw.layer.in_scene != 0 && *draw.layer.device != NULL;
}

uint32_t world_draw_world_state(void)
{
    return draw.resolved ? *draw.layer.world_state : 0u;
}

uint32_t world_draw_apply_state(uint32_t flags)
{
    return draw.resolved ? draw.layer.apply_state(flags) : 0u;
}

uint32_t world_draw_colour(uint32_t argb)
{
    const uint8_t *table;

    if (!draw.resolved || *draw.layer.gamma_on == 0) {
        return argb;
    }
    table = draw.layer.gamma_table;
    return (argb & 0xFF000000u) | ((uint32_t)table[(argb >> 16) & 0xFFu] << 16) |
           ((uint32_t)table[(argb >> 8) & 0xFFu] << 8) | (uint32_t)table[argb & 0xFFu];
}

void *world_draw_unbind(void)
{
    void *saved = *draw.layer.last_texture;

    draw.layer.bind_texture(NULL);
    return saved;
}

/* Binding nothing set the cell to NULL, so a saved NULL or the sentinel needs no call. */
void world_draw_rebind(void *saved)
{
    if (saved != NULL && saved != TEXTURE_NEVER_BOUND) {
        draw.layer.bind_texture(saved);
    }
}

/* DrawPrimitive out of the device's own table, read through guarded copies because the device
 * belongs to the driver and is not the engine's to vouch for. */
static draw_primitive_fn_t draw_primitive(void **device)
{
    uintptr_t table = 0;
    uintptr_t entry = 0;

    *device = *draw.layer.device;
    if (*device == NULL || !memory_try_read((uintptr_t)*device, &table, sizeof table) ||
        !memory_try_read(table + WORLD_DRAW_PRIMITIVE_SLOT, &entry, sizeof entry) ||
        entry == 0) {
        return NULL;
    }
    return (draw_primitive_fn_t)entry;
}

bool world_draw_triangles(const world_tl_vertex_t *vertices, uint32_t count, uint32_t flags)
{
    void               *device = NULL;
    draw_primitive_fn_t primitive;
    int32_t             limit;
    uint32_t            chunk;
    uint32_t            done = 0;

    if (!draw.resolved) {
        return false;
    }
    primitive = draw_primitive(&device);
    limit = *draw.layer.max_vertices;
    if (primitive == NULL || limit < 3) {
        return false;
    }
    chunk = ((uint32_t)limit < ENGINE_CEILING) ? (uint32_t)limit : ENGINE_CEILING;
    chunk -= chunk % 3u;
    count -= count % 3u;
    while (done < count) {
        uint32_t size = (count - done < chunk) ? count - done : chunk;
        long     result = primitive(device, PRIMITIVE_TRIANGLE_LIST, VERTEX_FORMAT,
                                    vertices + done, size, flags);

        if (result < 0) {
            if (draw.first_error == 0) {
                draw.first_error = (int32_t)result;
            }
            return false;
        }
        done += size;
    }
    return true;
}

int32_t world_draw_error(void)
{
    return draw.first_error;
}
