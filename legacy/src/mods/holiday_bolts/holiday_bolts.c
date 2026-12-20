/* holiday_bolts.c: see holiday_bolts.h. The install, the switch and the drawing. */
#include "holiday_bolts.h"

#include "bolt_colour.h"
#include "bolt_shape.h"

#include "common/detour.h"
#include "common/host_image.h"
#include "common/ini_switch.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/model_mesh.h"
#include "common/model_view.h"
#include "common/solid_draw.h"
#include "common/world_draw.h"

#include <windows.h>

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* A bolt's mesh has four or six corners. */
#define CORNERS_MOST 8u

/* Paler along the middle than at the edge, as a light is. Much more than this reads as pink. */
#define CORE         0.45f

static struct {
    bool              tried;
    bool              failed;
    bool              reported;
    ini_switch_t      on;
    detour_t          detour;
    bolt_colours_t    colours;
    solid_vertex_t    shape[BOLT_VERTICES];
    world_tl_vertex_t vertices[BOLT_VERTICES];
} bolts = { .on = { .section = "holiday_bolts", .key = "HolidayBolts" } };

static bool live(void)
{
    if (ini_switch_poll(&bolts.on)) {
        log_info(bolts.on.on ? "HolidayBolts=1: bolts are red and green from the next frame"
                             : "HolidayBolts=0: bolts look as the game draws them, the hook only "
                               "forwards to the engine");
        bolts.reported = false;
    }
    return bolts.on.on && !bolts.failed;
}

static bool bounds(const rd_mesh_t *mesh, float low[3], float high[3])
{
    float    corner[CORNERS_MOST][3];
    uint32_t i;
    int      k;

    if (mesh->vertex_count < 4u || mesh->vertex_count > CORNERS_MOST ||
        !memory_try_read(mesh->positions, corner, mesh->vertex_count * sizeof corner[0])) {
        return false;
    }
    memcpy(low, corner[0], sizeof corner[0]);
    memcpy(high, corner[0], sizeof corner[0]);
    for (i = 1; i < mesh->vertex_count; ++i) {
        for (k = 0; k < 3; ++k) {
            low[k]  = fminf(low[k], corner[i][k]);
            high[k] = fmaxf(high[k], corner[i][k]);
        }
    }
    return true;
}

/* False when the engine has to draw its own bolt after all. */
static bool draw_bolt(const rd_mesh_t *mesh, const float *matrix)
{
    solid_look_t look = { .paints = 1u, .light = { 1.0f, 1.0f, 1.0f }, .core = CORE };
    rd_thing_t   thing;
    rd_model_t   model;
    solid_eye_t  eye;
    float        low[3];
    float        high[3];
    uint32_t     key = 0;
    uint32_t     colour;
    uint32_t     count;

    if (mesh->geometry_mode == 0u || !model_mesh_holder(&thing, &model, &key) ||
        !bolt_model(model.name, sizeof model.name) || !bounds(mesh, low, high) ||
        !solid_draw_begin(&eye)) {
        return false;
    }
    count = bolt_shape_build(low, high, bolts.shape);
    if (count == 0u) {
        return false;
    }
    colour = bolt_colour_of(&bolts.colours, key, GetTickCount());
    if (bolt_second_mesh(mesh->name, sizeof mesh->name)) {
        colour = (colour == BOLT_RED) ? BOLT_GREEN : BOLT_RED;
    }
    look.palette = &BOLT_PAINT[colour];
    count = solid_draw_place(&eye, matrix, bolts.shape, count, &look, bolts.vertices);
    if (!solid_draw_submit(&eye, bolts.vertices, count)) {
        bolts.failed = true;
        log_error("DrawPrimitive refused a bolt with %08X, so bolts look as the game draws them "
                  "until the game is restarted", (unsigned)world_draw_error());
        return false;
    }
    if (!bolts.reported && count > 0u) {
        bolts.reported = true;
        log_info("the first bolt: %s, %u triangles", model.name, (unsigned)(count / 3u));
    }
    return true;
}

static void __cdecl hook_mesh_draw(const void *mesh, const float *matrix)
{
    if (mesh != NULL && matrix != NULL && memcmp(mesh, "shot", 4u) == 0 && live() &&
        draw_bolt((const rd_mesh_t *)mesh, matrix)) {
        return;
    }
    ((model_mesh_draw_fn_t)bolts.detour.original)(mesh, matrix);
}

void holiday_bolts_install(void)
{
    uintptr_t target;

    if (bolts.tried) {
        return;
    }
    bolts.tried = true;
    log_init("holiday_bolts", false);
    if (!host_image_resolve()) {
        log_error("no 32-bit host image, so no holiday bolts");
        return;
    }
    if (!world_draw_resolve() || !model_view_resolve() || !model_mesh_resolve()) {
        log_warning("a location the holiday bolts need did not resolve, nothing is installed");
        return;
    }
    target = model_mesh_draw();
    if (!detour_install(&bolts.detour, target, (const void *)hook_mesh_draw,
                        MODEL_MESH_DRAW_PROLOGUE)) {
        log_error("the detour on rdMesh_draw at %08X could not be placed, so there are no "
                  "holiday bolts", (unsigned)target);
        return;
    }
    log_info("installed: rdMesh_draw at %08X goes through holiday_bolts (%s). This machine's own "
             "picture, in a session too; off unless [holiday_bolts] HolidayBolts=1, read again "
             "about once a second", (unsigned)target,
             bolts.detour.chained ? "in front of a hook already there" : "the first hook on it");
}
