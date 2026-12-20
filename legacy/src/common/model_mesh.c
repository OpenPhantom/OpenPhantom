/* model_mesh.c: see model_mesh.h.
 *
 * Both patterns were counted against the retail image and match exactly once; the address quoted
 * with each is where it matched there. The one cell is read back out of its operand and held to lie
 * inside the image.
 */
#include "common/model_mesh.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/signature.h"

#include <stddef.h>
#include <stdint.h>

/* A body fading away under this, or coming apart, keeps the engine's own mesh. */
#define ALPHA_LEAST 0.5f

#define X 0x00   /* a masked byte in the patterns below */

/* --- 0x0040F1E0  rdMesh_draw(mesh, matrix) -----------------------------------------------------
 *   81 EC 34 01 00 00              sub esp,0x134
 *   53 55 56 8B B4 24 44 01 00 00  the mesh
 *   85 F6 57 0F 84 <rel32>         nothing for none
 *   89 35 <current mesh>
 *   8B 46 28 40 F7 D8 1B C0 83 E0 04 48   its light mode */
static const uint8_t SIG_MESH[] = {
    0x81, 0xEC, 0x34, 0x01, 0x00, 0x00, 0x53, 0x55, 0x56, 0x8B, 0xB4, 0x24, 0x44, 0x01, 0x00,
    0x00, 0x85, 0xF6, 0x57, 0x0F, 0x84, X, X, X, X, 0x89, 0x35, X, X, X, X, 0x8B, 0x46, 0x28,
    0x40, 0xF7, 0xD8, 0x1B, 0xC0, 0x83, 0xE0, 0x04, 0x48
};
static const uint8_t MSK_MESH[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_MESH == sizeof MSK_MESH, "mask length");

/* --- 0x0040F1B0  rdMesh_setCurrentThing(thing) --------------------------------------------------
 *   8B 44 24 04 85 C0 A3 <thing>   kept for the meshes that follow          (+0x07)
 *   74 13 D9 80 50 01 00 00 D8 0D  its alpha */
static const uint8_t SIG_THING[] = {
    0x8B, 0x44, 0x24, 0x04, 0x85, 0xC0, 0xA3, X, X, X, X, 0x74, 0x13, 0xD9, 0x80, 0x50, 0x01,
    0x00, 0x00, 0xD8, 0x0D
};
static const uint8_t MSK_THING[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_THING == sizeof MSK_THING, "mask length");
#define THING_CELL 0x07u

#undef X

enum {
    SITE_MESH,
    SITE_THING,
    SITE_COUNT
};

static signature_t sites[SITE_COUNT] = {
    SIGNATURE_ENTRY_DETOUR_MASKED("rdMesh_draw", SIG_MESH, MSK_MESH, MODEL_MESH_DRAW_PROLOGUE),
    SIGNATURE_ENTRY_MASKED("rdMesh_setCurrentThing", SIG_THING, MSK_THING)
};

static struct {
    bool                     tried;
    bool                     ready;
    const volatile uint32_t *thing;      /* the model being drawn, a pointer, 0x005B8E68 */
} cells;

bool model_mesh_resolve(void)
{
    uint32_t cell = 0;

    if (cells.tried) {
        return cells.ready;
    }
    cells.tried = true;
    if (signature_resolve_table(sites, SITE_COUNT) != SITE_COUNT ||
        !memory_read_image_cell(sites[SITE_THING].address + THING_CELL, sizeof cell, &cell)) {
        log_warning("the engine's mesh draw did not resolve (see the lines above)");
        return false;
    }
    cells.thing = (const volatile uint32_t *)(uintptr_t)cell;
    cells.ready = true;
    return true;
}

uintptr_t model_mesh_draw(void)
{
    return cells.ready ? sites[SITE_MESH].address : 0u;
}

bool model_mesh_holder(rd_thing_t *thing, rd_model_t *model, uint32_t *key)
{
    uint32_t pointer = cells.ready ? *cells.thing : 0u;

    if (pointer == 0u || !memory_try_read(pointer, thing, sizeof *thing) ||
        thing->type != RD_THING_MODEL || !(thing->alpha >= ALPHA_LEAST) ||
        thing->dissolve != 0.0f || !memory_try_read(thing->model, model, sizeof *model)) {
        return false;
    }
    model->name[sizeof model->name - 1u] = '\0';
    if (key != NULL) {
        *key = pointer;
    }
    return true;
}
