/* model_view.c: see model_view.h.
 *
 * Every pattern below was counted against the retail image and matches exactly once; the address
 * quoted with each is where it matched there. Absolute operands and call displacements are masked
 * and read back, every cell read out of an operand is held to lie inside the image, and where one
 * cell is named by two operands both have to agree.
 */
#include "common/model_view.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/numeric.h"
#include "common/signature.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>

/* The nearest a triangle is drawn. A camera inside or against a model, as the first person cheat
 * and close cutscene shots put it, would otherwise fill the picture with it. */
#define NEAREST         0.5f

/* The compare cell's D3DCMP_GREATER, the value rdMesh_transformVerts tests (0x0040F117). */
#define COMPARE_GREATER 0x10u

#define X 0x00   /* a masked byte in the patterns below */

/* --- 0x00438E78  fx_thingDraw(obj, pose, mode, draw halos), cdecl, returns nothing -----------
 *   55 8B EC                 push ebp / mov ebp,esp
 *   83 7D 14 00              cmp [ebp+0x14],0          the fourth argument
 *   74 0C 8B 45 08 50 E8 <rel32> 83 C4 04             halo_drawForThing(obj)
 *   8B 4D 08 8B 11 83 E2 01 85 D2 74 22               the shield, when flag bit 0 is set
 * The first seven bytes are the detour's: two whole instructions and no relative operand. Its
 * callers are bapobj_drawAll at 0x0041170D, which passes mode 0 and bapthing_dispatch's answer
 * as the fourth argument, and bapobj_drawMirrored at 0x00414A43, which passes mode 1 for a
 * reflection; both push four arguments and pop 0x10. An E8 sweep of the image finds no other
 * call and no data word holds the address. The tail from 0x00438E7F also matches once. */
static const uint8_t SIG_THING_DRAW[] = {
    0x55, 0x8B, 0xEC, 0x83, 0x7D, 0x14, 0x00, 0x74, 0x0C, 0x8B, 0x45, 0x08, 0x50, 0xE8,
    X, X, X, X, 0x83, 0xC4, 0x04, 0x8B, 0x4D, 0x08, 0x8B, 0x11, 0x83, 0xE2, 0x01, 0x85, 0xD2,
    0x74, 0x22
};
static const uint8_t MSK_THING_DRAW[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF
};

/* --- 0x0040F210  rdMesh_draw composes the camera with the node's matrix -----------------------
 *   8B 46 24 85 C0 0F 84 <rel32>          a mesh whose geometry mode is 0 is not drawn
 *   8B 0D <cell>                          mov ecx,[rdCamera_pCurCamera]          (+0x0D)
 *   8B BC 24 4C 01 00 00 83 C1 08 57      the camera's world transform at +8     (+0x1A)
 *   8D 94 24 B8 00 00 00 51 52 E8 <rel32> bapmap_matMul3(local, camera + 8, node matrix)
 *   A1
 * This is the very product every vertex of a model is drawn through, so a mesh put
 * through the same camera lands on the model. */
static const uint8_t SIG_MESH_CAMERA[] = {
    0x8B, 0x46, 0x24, 0x85, 0xC0, 0x0F, 0x84, X, X, X, X, 0x8B, 0x0D, X, X, X, X,
    0x8B, 0xBC, 0x24, 0x4C, 0x01, 0x00, 0x00, 0x83, 0xC1, 0x08, 0x57,
    0x8D, 0x94, 0x24, 0xB8, 0x00, 0x00, 0x00, 0x51, 0x52, 0xE8, X, X, X, X, 0xA1
};
static const uint8_t MSK_MESH_CAMERA[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF
};
#define CAMERA_CELL        0x0Du
/* The camera's world transform inside it, a literal of the pattern at +0x1A. */
#define CAMERA_TRANSFORM   8u

/* --- 0x0040EF45  rdMesh_cacheViewport, five bytes in, past `mov eax,[camera]` ------------------
 *   8B 48 04 8B 51 08 89 15 <centre x>          the canvas's centre                    (+0x08)
 *   8B 48 04 8B 51 0C 89 15 <centre y>                                                 (+0x14)
 *   8B 48 3C 89 0D <focal>                      the camera's focal length in pixels    (+0x1D)
 *   8B 50 48 D9 42 08 D8 3D <1.0> D9 1D <depth scale>   1 / the projection's +8          (+0x2F)
 * The cells every model vertex is projected with (rdMesh_transformVerts, 0x0040EFD0); bapdraw_
 * setFrameState copies them out of the camera once a frame. */
static const uint8_t SIG_VIEWPORT[] = {
    0x8B, 0x48, 0x04, 0x8B, 0x51, 0x08, 0x89, 0x15, X, X, X, X,
    0x8B, 0x48, 0x04, 0x8B, 0x51, 0x0C, 0x89, 0x15, X, X, X, X,
    0x8B, 0x48, 0x3C, 0x89, 0x0D, X, X, X, X,
    0x8B, 0x50, 0x48, 0xD9, 0x42, 0x08, 0xD8, 0x3D, X, X, X, X, 0xD9, 0x1D, X, X, X, X
};
static const uint8_t MSK_VIEWPORT[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0
};
#define VIEWPORT_CENTRE_X 0x08u
#define VIEWPORT_CENTRE_Y 0x14u
#define VIEWPORT_FOCAL    0x1Du
#define VIEWPORT_DEPTH    0x2Fu

/* --- 0x0040F0F3  rdMesh_transformVerts, the near test and the depth word ----------------------
 *   D8 1D <near> DF E0 F6 C4 01 74 03 80 09 10      the near plane's clip bit
 *   58 83 F8 00 74 22 D9 E8 D8 77 08 D9 57 08       1 / depth
 *   D8 0D <depth scale>                             times the scale                     (+0x20)
 *   83 3D <compare> 10                              GREATER takes it as it is, any other
 *                                                   compare one minus it                (+0x26)
 * So a model vertex's z is scale / depth, or 1 - scale / depth. */
static const uint8_t SIG_DEPTH[] = {
    0xD8, 0x1D, X, X, X, X, 0xDF, 0xE0, 0xF6, 0xC4, 0x01, 0x74, 0x03, 0x80, 0x09, 0x10,
    0x58, 0x83, 0xF8, 0x00, 0x74, 0x22, 0xD9, 0xE8, 0xD8, 0x77, 0x08, 0xD9, 0x57, 0x08,
    0xD8, 0x0D, X, X, X, X, 0x83, 0x3D, X, X, X, X, 0x10
};
static const uint8_t MSK_DEPTH[] = {
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF
};
#define DEPTH_SCALE   0x20u
#define DEPTH_COMPARE 0x26u

#undef X

_Static_assert(sizeof SIG_THING_DRAW == 33u && sizeof MSK_THING_DRAW == 33u, "mask length");
_Static_assert(sizeof SIG_MESH_CAMERA == 43u && sizeof MSK_MESH_CAMERA == 43u, "mask length");
_Static_assert(sizeof SIG_VIEWPORT == 51u && sizeof MSK_VIEWPORT == 51u, "mask length");
_Static_assert(sizeof SIG_DEPTH == 43u && sizeof MSK_DEPTH == 43u, "mask length");

enum {
    SITE_THING_DRAW,
    SITE_MESH_CAMERA,
    SITE_VIEWPORT,
    SITE_DEPTH,
    SITE_COUNT
};

static signature_t sites[SITE_COUNT] = {
    SIGNATURE_ENTRY_DETOUR_MASKED("fx_thingDraw", SIG_THING_DRAW, MSK_THING_DRAW,
                                  MODEL_THING_DRAW_PROLOGUE),
    SIGNATURE_ENTRY_MASKED("model camera", SIG_MESH_CAMERA, MSK_MESH_CAMERA),
    SIGNATURE_ENTRY_MASKED("model viewport", SIG_VIEWPORT, MSK_VIEWPORT),
    SIGNATURE_ENTRY_MASKED("model depth", SIG_DEPTH, MSK_DEPTH)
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

static const volatile float *float_cell(int site, uint32_t offset)
{
    return (const volatile float *)cell_at(site, offset, sizeof(float));
}

static struct {
    bool                     tried;
    bool                     ready;
    uintptr_t                thing_draw;   /* fx_thingDraw, 0x00438E78 */
    const volatile uint32_t *camera;       /* rdCamera_pCurCamera, 0x006F83E4 */
    const volatile float    *centre_x;     /* the model pipeline's projection, 0x005B8E5C */
    const volatile float    *centre_y;     /* 0x005B5FE8 */
    const volatile float    *focal;        /* 0x005B6438 */
    const volatile float    *depth_scale;  /* 1 / the projection's depth scale, 0x005B5FFC */
    const volatile uint32_t *z_compare;    /* 0x10 when nearer is a larger z, 0x00866FC8 */
} cells;

bool model_view_resolve(void)
{
    if (cells.tried) {
        return cells.ready;
    }
    cells.tried = true;
    if (!world_project_resolve()) {
        log_warning("the engine's projection did not resolve, so nothing is drawn on models");
        return false;
    }
    if (signature_resolve_table(sites, SITE_COUNT) != SITE_COUNT) {
        log_warning("a location drawing on models needs did not resolve (see the lines above)");
        return false;
    }
    cells.thing_draw  = sites[SITE_THING_DRAW].address;
    cells.camera      = (const volatile uint32_t *)cell_at(SITE_MESH_CAMERA, CAMERA_CELL, 4);
    cells.centre_x    = float_cell(SITE_VIEWPORT, VIEWPORT_CENTRE_X);
    cells.centre_y    = float_cell(SITE_VIEWPORT, VIEWPORT_CENTRE_Y);
    cells.focal       = float_cell(SITE_VIEWPORT, VIEWPORT_FOCAL);
    cells.depth_scale = float_cell(SITE_VIEWPORT, VIEWPORT_DEPTH);
    cells.z_compare   = (const volatile uint32_t *)cell_at(SITE_DEPTH, DEPTH_COMPARE, 4);
    if (cells.camera == NULL || cells.centre_x == NULL || cells.centre_y == NULL ||
        cells.focal == NULL || cells.depth_scale == NULL || cells.z_compare == NULL) {
        log_warning("a cell of the model projection did not resolve inside the image");
        return false;
    }
    if (cells.depth_scale != float_cell(SITE_DEPTH, DEPTH_SCALE)) {
        log_warning("the viewport cache and the vertex transform name two different depth "
                    "scale cells");
        return false;
    }
    log_info("fx_thingDraw %08X, camera cell %08X (+%u), centre %08X %08X, focal %08X, depth "
             "scale %08X, depth compare %08X", (unsigned)cells.thing_draw,
             (unsigned)(uintptr_t)cells.camera, (unsigned)CAMERA_TRANSFORM,
             (unsigned)(uintptr_t)cells.centre_x, (unsigned)(uintptr_t)cells.centre_y,
             (unsigned)(uintptr_t)cells.focal, (unsigned)(uintptr_t)cells.depth_scale,
             (unsigned)(uintptr_t)cells.z_compare);
    cells.ready = true;
    return true;
}

uintptr_t model_view_thing_draw(void)
{
    return cells.ready ? cells.thing_draw : 0u;
}

bool model_view_read(world_view_t *view, float *nearest, float *world_z_scale)
{
    uint32_t camera = cells.ready ? *cells.camera : 0u;
    float    least;

    if (camera == 0u || !world_project_read(view) ||
        !memory_try_read(camera + CAMERA_TRANSFORM, view->m, sizeof view->m)) {
        return false;
    }
    if (world_z_scale != NULL) {
        *world_z_scale = view->z_scale;
    }
    view->focal     = *cells.focal;
    view->centre_x  = *cells.centre_x;
    view->centre_y  = *cells.centre_y;
    view->z_scale   = *cells.depth_scale;
    view->z_greater = (*cells.z_compare == COMPARE_GREATER);
    least = fmaxf(NEAREST, view->z_scale);
    if (nearest != NULL) {
        *nearest = least;
    }
    return numeric_is_finite(view->focal) && numeric_is_finite(least);
}
