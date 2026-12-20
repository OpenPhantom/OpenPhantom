/* sleigh_vehicles.c: see sleigh_vehicles.h. */
#include "sleigh_vehicles.h"

#include "santa_sleighs.h"
#include "sleigh_draw.h"
#include "sleigh_fleet.h"

#include "common/detour.h"
#include "common/ini_switch.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/model_frame.h"
#include "common/model_mesh.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define CORNERS_MOST 2048u

static struct {
    ini_switch_t on;
    detour_t     detour;
    uint32_t     misfit;                 /* the model whose body had another size, or 0 */
    uint32_t     reported;               /* a bit a kind of sleigh */
    float        corner[CORNERS_MOST][3];
} vehicles = { .on = { .section = SLEIGH_SECTION, .key = "Vehicles" } };

static bool live(void)
{
    if (ini_switch_poll(&vehicles.on)) {
        log_info(vehicles.on.on ? "Vehicles=1: vehicles are sleighs from the next frame"
                                : "Vehicles=0: vehicles look as the game draws them, the hook "
                                  "only forwards to the engine");
        vehicles.reported = 0u;
        vehicles.misfit = 0u;
    }
    return vehicles.on.on && sleigh_draw_works();
}

static bool bounds(const rd_mesh_t *mesh, float low[3], float high[3])
{
    uint32_t i;
    int      k;

    if (mesh->vertex_count == 0u || mesh->vertex_count > CORNERS_MOST ||
        !memory_try_read(mesh->positions, vehicles.corner,
                         mesh->vertex_count * sizeof vehicles.corner[0])) {
        return false;
    }
    memcpy(low, vehicles.corner[0], sizeof vehicles.corner[0]);
    memcpy(high, vehicles.corner[0], sizeof vehicles.corner[0]);
    for (i = 1; i < mesh->vertex_count; ++i) {
        for (k = 0; k < 3; ++k) {
            low[k]  = fminf(low[k], vehicles.corner[i][k]);
            high[k] = fmaxf(high[k], vehicles.corner[i][k]);
        }
    }
    return true;
}

/* False when the body is not the game's, and the vehicle then stays as it is. */
static bool stand_in(const rd_thing_t *thing, const rd_model_t *model, const rd_mesh_t *mesh,
                     sleigh_kind_t kind, const float *matrix)
{
    float shift[12] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };
    float low[3];
    float high[3];
    float place[12];
    float light[3];

    if (!bounds(mesh, low, high) || !sleigh_fleet_shift(kind, low, high, &shift[9])) {
        if (vehicles.misfit != thing->model) {
            vehicles.misfit = thing->model;
            log_info("%s has another size than the game's, so it stays as it is", model->name);
        }
        return false;
    }
    model_compose(matrix, shift, place);
    sleigh_light(thing, model, light);
    sleigh_draw(kind, place, light);
    if ((vehicles.reported & (1u << kind)) == 0u) {
        vehicles.reported |= 1u << kind;
        log_info("the first sleigh for %s", model->name);
    }
    return true;
}

/* The body comes before the other parts of a vehicle, so a misfit is known when they come. */
static void __cdecl hook_mesh_draw(const void *mesh, const float *matrix)
{
    const rd_mesh_t *ours = (const rd_mesh_t *)mesh;
    rd_thing_t       thing;
    rd_model_t       model;
    sleigh_kind_t    kind = SLEIGH_OWN;

    if (mesh != NULL && matrix != NULL && sleigh_fleet_may_be(ours->name) && live() &&
        model_mesh_holder(&thing, &model, NULL)) {
        sleigh_part_t part = sleigh_fleet_find(model.name, sizeof model.name, ours->name,
                                               sizeof ours->name, &kind);

        if ((part == SLEIGH_HIDDEN && thing.model != vehicles.misfit) ||
            (part == SLEIGH_BODY && ours->geometry_mode != 0u &&
             stand_in(&thing, &model, ours, kind, matrix))) {
            return;
        }
    }
    ((model_mesh_draw_fn_t)vehicles.detour.original)(mesh, matrix);
}

bool sleigh_vehicles_install(void)
{
    uintptr_t target;

    if (!model_mesh_resolve()) {
        return false;
    }
    target = model_mesh_draw();
    if (!detour_install(&vehicles.detour, target, (const void *)hook_mesh_draw,
                        MODEL_MESH_DRAW_PROLOGUE)) {
        log_error("the detour on rdMesh_draw at %08X could not be placed, so vehicles keep their "
                  "look", (unsigned)target);
        return false;
    }
    return true;
}
