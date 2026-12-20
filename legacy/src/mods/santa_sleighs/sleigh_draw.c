/* sleigh_draw.c: see sleigh_draw.h. */
#include "sleigh_draw.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/model_frame.h"
#include "common/solid_draw.h"
#include "common/world_draw.h"

#include <stddef.h>
#include <stdint.h>

#define DAYLIGHT     0.78f
#define MESHES_MOST  40u

/* A part with fewer corners says little about the light, and more than this many are not read. */
#define CORNERS_LEAST 8u
#define CORNERS_MOST  256u

typedef struct shape {
    uint32_t       count;
    solid_vertex_t vertex[SLEIGH_VERTICES_MOST];
} shape_t;

static struct {
    bool              failed;
    shape_t           shape[SLEIGH_KINDS];      /* each built when first drawn */
    uint32_t          lit[CORNERS_MOST];
    world_tl_vertex_t vertices[SLEIGH_VERTICES_MOST];
} draw;

bool sleigh_draw_works(void)
{
    return !draw.failed;
}

void sleigh_draw(sleigh_kind_t kind, const float matrix[12], const float light[3])
{
    solid_look_t look = { .palette = SLEIGH_PAINT, .paints = SLEIGH_PAINTS,
                          .light = { light[0], light[1], light[2] } };
    shape_t     *shape = &draw.shape[kind];
    solid_eye_t  eye;
    uint32_t     count;
    bool         whole = true;

    if (draw.failed || !solid_draw_begin(&eye)) {
        return;
    }
    if (shape->count == 0u) {
        shape->count = sleigh_shape_build(sleigh_fleet_cut(kind), shape->vertex, &whole);
        if (!whole) {
            log_warning("sleigh %d does not fit its buffer, a piece of it is missing", (int)kind);
        }
    }
    count = solid_draw_place(&eye, matrix, shape->vertex, shape->count, &look, draw.vertices);
    if (!solid_draw_submit(&eye, draw.vertices, count)) {
        draw.failed = true;
        log_error("DrawPrimitive refused a sleigh with %08X, so there are none until the game is "
                  "restarted", (unsigned)world_draw_error());
    }
}

static bool light_of(const rd_thing_t *thing, const rd_model_t *model, const rd_mesh_t *mesh,
                     float light[3])
{
    sleigh_kind_t kind = SLEIGH_OWN;
    uint32_t      array;
    uint32_t      count;

    if (mesh->geometry_mode == 0u || mesh->vertex_count < CORNERS_LEAST ||
        mesh->colour_slot >= RD_COLOUR_SLOTS ||
        sleigh_fleet_find(model->name, sizeof model->name, mesh->name, sizeof mesh->name, &kind) >
            SLEIGH_KEPT) {
        return false;
    }
    array = thing->colours[mesh->colour_slot];
    count = (mesh->vertex_count < CORNERS_MOST) ? mesh->vertex_count : CORNERS_MOST;
    return array != 0u && memory_try_read(array, draw.lit, count * sizeof draw.lit[0]) &&
           model_light(draw.lit, count, light);
}

void sleigh_light(const rd_thing_t *thing, const rd_model_t *model, float light[3])
{
    const rd_geoset_t *set = &model->geosets[(model->default_geoset < 4u) ? model->default_geoset
                                                                           : 0u];
    rd_mesh_t          mesh;
    uint32_t           i;

    for (i = 0; i < set->count && i < MESHES_MOST; ++i) {
        if (memory_try_read(set->meshes + i * sizeof mesh, &mesh, sizeof mesh) &&
            light_of(thing, model, &mesh, light)) {
            return;
        }
    }
    light[0] = DAYLIGHT;
    light[1] = DAYLIGHT;
    light[2] = DAYLIGHT;
}
