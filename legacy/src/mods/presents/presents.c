/* presents.c: see presents.h. The install, the switch and the drawing. */
#include "presents.h"

#include "present_shape.h"
#include "present_wrap.h"

#include "common/detour.h"
#include "common/host_image.h"
#include "common/ini_switch.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/model_frame.h"
#include "common/model_mesh.h"
#include "common/model_view.h"
#include "common/solid_draw.h"
#include "common/world_draw.h"

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* The largest mesh of a pickup has 80 corners. */
#define CORNERS_MOST 256u

/* The light on a present when the mesh inside it carries none. */
#define UNLIT_LIGHT  0.75f

static struct {
    bool              tried;
    bool              failed;
    bool              reported;
    ini_switch_t      on;
    detour_t          detour;
    float             corner[CORNERS_MOST][3];
    uint32_t          lit[CORNERS_MOST];
    solid_vertex_t    shape[PRESENT_VERTICES];
    world_tl_vertex_t vertices[PRESENT_VERTICES];
} presents = { .on = { .section = "presents", .key = "Presents" } };

static bool live(void)
{
    if (ini_switch_poll(&presents.on)) {
        log_info(presents.on.on ? "Presents=1: pickups are presents from the next frame"
                                : "Presents=0: pickups look as the game draws them, the hook only "
                                  "forwards to the engine");
        presents.reported = false;
    }
    return presents.on.on && !presents.failed;
}

/* The first letters of the meshes a wrapped model has, so that the many others cost one compare. */
static bool may_be_ours(const rd_mesh_t *mesh)
{
    return memcmp(mesh->name, "pistol", 6u) == 0 || memcmp(mesh->name, "bottle", 6u) == 0 ||
           memcmp(mesh->name, "water", 5u) == 0 || memcmp(mesh->name, "shield", 6u) == 0;
}

static bool bounds(const rd_mesh_t *mesh, float low[3], float high[3])
{
    uint32_t i;
    int      k;

    if (mesh->vertex_count == 0u || mesh->vertex_count > CORNERS_MOST ||
        !memory_try_read(mesh->positions, presents.corner,
                         mesh->vertex_count * sizeof presents.corner[0])) {
        return false;
    }
    memcpy(low, presents.corner[0], sizeof presents.corner[0]);
    memcpy(high, presents.corner[0], sizeof presents.corner[0]);
    for (i = 1; i < mesh->vertex_count; ++i) {
        for (k = 0; k < 3; ++k) {
            low[k]  = fminf(low[k], presents.corner[i][k]);
            high[k] = fmaxf(high[k], presents.corner[i][k]);
        }
    }
    return true;
}

/* The average light the engine has just put on the mesh. */
static void light_of(const rd_thing_t *thing, const rd_mesh_t *mesh, float light[3])
{
    uint32_t array = (mesh->colour_slot < RD_COLOUR_SLOTS) ? thing->colours[mesh->colour_slot]
                                                           : 0u;

    if (array == 0u ||
        !memory_try_read(array, presents.lit, mesh->vertex_count * sizeof presents.lit[0]) ||
        !model_light(presents.lit, mesh->vertex_count, light)) {
        light[0] = UNLIT_LIGHT;
        light[1] = UNLIT_LIGHT;
        light[2] = UNLIT_LIGHT;
    }
}

static void draw_box(const rd_thing_t *thing, const rd_mesh_t *mesh, const char *model,
                     const float *matrix, const float (*paint)[3])
{
    solid_look_t look = { .palette = paint, .paints = PRESENT_PAINTS };
    solid_eye_t  eye;
    float        low[3];
    float        high[3];
    uint32_t     count;

    if (!solid_draw_begin(&eye) || !bounds(mesh, low, high)) {
        return;
    }
    light_of(thing, mesh, look.light);
    count = present_shape_build(low, high, presents.shape);
    count = solid_draw_place(&eye, matrix, presents.shape, count, &look, presents.vertices);
    if (!solid_draw_submit(&eye, presents.vertices, count)) {
        presents.failed = true;
        log_error("DrawPrimitive refused a present with %08X, so pickups look like pickups until "
                  "the game is restarted", (unsigned)world_draw_error());
    } else if (!presents.reported && count > 0u) {
        presents.reported = true;
        log_info("the first present: round %s, %u triangles", model, (unsigned)(count / 3u));
    }
}

/* The engine draws the thing first and works out the light on it. The box then covers it whole. */
static void __cdecl hook_mesh_draw(const void *mesh, const float *matrix)
{
    model_mesh_draw_fn_t original = (model_mesh_draw_fn_t)presents.detour.original;
    const rd_mesh_t     *ours = (const rd_mesh_t *)mesh;
    const float        (*paint)[3] = NULL;
    rd_thing_t           thing;
    rd_model_t           model;
    present_part_t       part = PRESENT_NONE;

    if (mesh != NULL && matrix != NULL && may_be_ours(ours) && live() &&
        model_mesh_holder(&thing, &model, NULL)) {
        part = present_wrap_find(model.name, sizeof model.name, ours->name, sizeof ours->name,
                                 &paint);
    }
    if (part != PRESENT_HIDDEN) {
        original(mesh, matrix);
    }
    if (part == PRESENT_WRAPPED && ours->geometry_mode != 0u) {
        draw_box(&thing, ours, model.name, matrix, paint);
    }
}

void presents_install(void)
{
    uintptr_t target;

    if (presents.tried) {
        return;
    }
    presents.tried = true;
    log_init("presents", false);
    if (!host_image_resolve()) {
        log_error("no 32-bit host image, so no presents");
        return;
    }
    if (!world_draw_resolve() || !model_view_resolve() || !model_mesh_resolve()) {
        log_warning("a location the presents need did not resolve, nothing is installed");
        return;
    }
    target = model_mesh_draw();
    if (!detour_install(&presents.detour, target, (const void *)hook_mesh_draw,
                        MODEL_MESH_DRAW_PROLOGUE)) {
        log_error("the detour on rdMesh_draw at %08X could not be placed, so there are no "
                  "presents", (unsigned)target);
        return;
    }
    log_info("installed: rdMesh_draw at %08X goes through presents (%s). This machine's own "
             "picture, in a session too; off unless [presents] Presents=1, read again about once "
             "a second", (unsigned)target,
             presents.detour.chained ? "in front of a hook already there" : "the first hook on it");
}
