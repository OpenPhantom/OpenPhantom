/* cane_draw.c: see cane_draw.h. */
#include "cane_draw.h"

#include "candy_canes.h"
#include "cane_colour.h"

#include "common/detour.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/model_mesh.h"
#include "common/model_records.h"
#include "common/solid_draw.h"
#include "common/world_draw.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* The start of the mesh's name: sabreblad01 and 02, and Maul's sabreblade1 and 2. */
#define BLADE_NAME      "sabreblad"
#define BLADE_NAME_SIZE 9u
#define BLADE_CORNERS   4u

static struct {
    detour_t          detour;
    cane_look_t       look;
    bool              failed;
    bool              reported;
    solid_vertex_t    cane[CANE_VERTICES_MOST];
    world_tl_vertex_t vertices[CANE_VERTICES_MOST];
} draw;

static bool submit(const solid_eye_t *eye, uint32_t count, const char *model)
{
    bool drawn = solid_draw_submit(eye, draw.vertices, count);

    if (!drawn) {
        draw.failed = true;
        log_error("DrawPrimitive refused a candy cane with %08X, so blades look like blades "
                  "until the game is restarted", (unsigned)world_draw_error());
    } else if (!draw.reported) {
        draw.reported = true;
        log_info("the first candy cane: on %s, %u triangles", model, (unsigned)(count / 3u));
    }
    return drawn;
}

/* False when the engine has to draw its own blade after all. */
static bool draw_cane(const rd_mesh_t *mesh, const float *matrix)
{
    /* The engine draws a blade at full brightness whatever the room is like (light mode 0). */
    solid_look_t look = { .light = { 1.0f, 1.0f, 1.0f } };
    float        palette[2][3];
    rd_thing_t   thing;
    rd_model_t   model;
    solid_eye_t  eye;
    float        corner[BLADE_CORNERS][3];
    uint32_t     count;

    if (draw.failed || mesh->vertex_count != BLADE_CORNERS ||
        !model_mesh_holder(&thing, &model, NULL) ||
        !memory_try_read(mesh->positions, corner, sizeof corner) || !solid_draw_begin(&eye)) {
        return false;
    }
    count = cane_shape_build((const float (*)[3])corner, &draw.look.style, draw.cane);
    if (count == 0u) {
        return true;             /* a blade still in its hilt */
    }
    memcpy(palette[CANE_PAINT_WHITE], CANE_WHITE, sizeof palette[0]);
    memcpy(palette[CANE_PAINT_STRIPE],
           cane_colour_stripe(model.name, sizeof model.name, draw.look.own_colours),
           sizeof palette[0]);
    look.palette = (const float (*)[3])palette;
    look.paints  = 2u;
    count = solid_draw_place(&eye, matrix, draw.cane, count, &look, draw.vertices);
    return count == 0u || submit(&eye, count, model.name);
}

/* Every mesh of every model passes here, so the name is compared before anything else is done. The
 * engine reads the same record in its next instructions. */
static void __cdecl hook_mesh_draw(const void *mesh, const float *matrix)
{
    if (mesh != NULL && matrix != NULL && memcmp(mesh, BLADE_NAME, BLADE_NAME_SIZE) == 0) {
        candy_canes_poll();
        if (candy_canes_live() && draw_cane((const rd_mesh_t *)mesh, matrix)) {
            return;
        }
    }
    ((model_mesh_draw_fn_t)draw.detour.original)(mesh, matrix);
}

bool cane_draw_install(void)
{
    uintptr_t target = model_mesh_draw();

    if (target == 0u || !detour_install(&draw.detour, target, (const void *)hook_mesh_draw,
                                        MODEL_MESH_DRAW_PROLOGUE)) {
        log_error("the detour on rdMesh_draw at %08X could not be placed, so there are no candy "
                  "canes", (unsigned)target);
        return false;
    }
    log_info("rdMesh_draw at %08X goes through candy_canes (%s)", (unsigned)target,
             draw.detour.chained ? "in front of a hook already there" : "the first hook on it");
    return true;
}

void cane_draw_set_look(const cane_look_t *look)
{
    draw.look = *look;
}

void cane_draw_reset_report(void)
{
    draw.reported = false;
}
