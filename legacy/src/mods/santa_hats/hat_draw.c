/* hat_draw.c: see hat_draw.h. */
#include "hat_draw.h"

#include "hat_cache.h"
#include "hat_frame.h"
#include "hat_mesh.h"
#include "santa_hats.h"

#include "common/detour.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/model_view.h"
#include "common/numeric.h"
#include "common/world_draw.h"
#include "common/world_project.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* A thing drawn at under half its opacity is fading in or out; the engine draws it blended
 * (thing alpha times 255 at 0x0040FF15) and an opaque hat would stand out of it. */
#define ALPHA_LEAST     0.5f

/* The light on a head whose mesh carries no lit colours. */
#define UNLIT_LIGHT     0.75f

static struct {
    detour_t            detour;
    bool                failed;
    bool                reported;
    bool                warned_depth;
    float               world_z_scale;   /* the world's own, kept for the first report */
    float               camera[HAT_VERTICES][3];
    float               depth[HAT_VERTICES];
    world_tl_vertex_t   projected[HAT_VERTICES];
    uint16_t            kept[HAT_INDICES];
    world_tl_vertex_t   vertices[HAT_INDICES];
    uint32_t            lit[HAT_HEAD_MOST_VERTICES];
} draw;

/* What one character is drawn with. */
typedef struct character {
    rd_thing_t     thing;
    const hat_model_t *hat;
    float              head[12];   /* the head node's matrix, model to world */
} character_t;

/* No node from the head up to the root's child is hidden, and the head mesh is not. A hidden
 * node's subtree keeps last frame's matrices, so a hat on it would float. */
static bool head_shown(const character_t *c)
{
    const hat_model_t *hat = c->hat;
    int32_t            hidden = 0;
    uint32_t           i;

    for (i = 0; i < hat->chain_count; ++i) {
        if (!memory_try_read(c->thing.node_hidden + hat->chain[i] * sizeof hidden, &hidden,
                             sizeof hidden) || hidden != 0) {
            return false;
        }
    }
    return memory_try_read(c->thing.mesh_hidden + hat->head_mesh * sizeof hidden, &hidden,
                           sizeof hidden) && hidden == 0;
}

static bool read_character(const void *obj, character_t *c)
{
    uint32_t thing = 0;

    if (!memory_try_read((uintptr_t)obj + BAP_OBJ_THING, &thing, sizeof thing) ||
        !memory_try_read(thing, &c->thing, sizeof c->thing) ||
        c->thing.type != RD_THING_MODEL || !(c->thing.alpha >= ALPHA_LEAST) ||
        c->thing.dissolve != 0.0f) {
        return false;
    }
    c->hat = hat_cache_find(c->thing.model);
    return c->hat != NULL && head_shown(c) &&
           memory_try_read(c->thing.node_matrices + c->hat->head_num * RD_MATRIX_SIZE, c->head,
                           sizeof c->head);
}

/* The average light the engine put on the head this frame. */
static void head_light(const character_t *c, float light[3])
{
    uint32_t array = c->thing.colours[c->hat->colour_slot];
    uint32_t count = c->hat->head_vertices;

    if (array == 0u || !memory_try_read(array, draw.lit, count * sizeof draw.lit[0]) ||
        !model_light(draw.lit, count, light)) {
        light[0] = UNLIT_LIGHT;
        light[1] = UNLIT_LIGHT;
        light[2] = UNLIT_LIGHT;
    }
}

/* Every hat vertex into the camera, coloured and projected; one nearer than `nearest` is left
 * unprojected and its depth says so. */
static void place_vertices(const hat_mesh_t *mesh, const float to_camera[12],
                           const world_view_t *view, const float light[3], float nearest)
{
    uint32_t i;

    for (i = 0; i < mesh->vertex_count; ++i) {
        world_tl_vertex_t *out = &draw.projected[i];
        float             *p = draw.camera[i];
        float              n[3];
        float              distance;
        float              facing = 0.0f;
        uint32_t           rgb;

        model_transform(to_camera, mesh->position[i], p);
        draw.depth[i] = p[1];
        if (!(p[1] >= nearest) || !world_project(view, p, out)) {
            draw.depth[i] = -1.0f;
            continue;
        }
        distance = sqrtf(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
        if (model_turn(to_camera, mesh->normal[i], n) && distance > 0.0f) {
            facing = -(n[0] * p[0] + n[1] * p[1] + n[2] * p[2]) / distance;
        }
        rgb = hat_shade(mesh->white[i] != 0u, light, facing, mesh->tone[i]);
        out->diffuse  = world_draw_colour(0xFF000000u | rgb);
        out->specular = world_fog_specular(view, p[1]);
        out->tu       = 0.0f;
        out->tv       = 0.0f;
    }
}

/* Opaque, depth tested and written, the world's fog, no texture: MODULATE with nothing bound
 * draws the diffuse colour. The flags leave clipping to the device, as drawNGon's do for a face
 * that crosses the picture's edge. */
static void submit(uint32_t world, uint32_t count, const hat_model_t *hat, float z_scale)
{
    uint32_t state = WORLD_STATE_ALWAYS | WORLD_STATE_Z_TEST | WORLD_STATE_Z_WRITE |
                     (world & WORLD_STATE_FOG);
    void    *texture = world_draw_unbind();
    uint32_t before = world_draw_apply_state(state);
    bool     drawn = world_draw_triangles(draw.vertices, count, WORLD_DRAW_CLIPPED);

    (void)world_draw_apply_state(before);
    world_draw_rebind(texture);
    if (!drawn) {
        draw.failed = true;
        log_error("DrawPrimitive refused a hat with %08X, so no more hats are drawn until the "
                  "game is restarted", (unsigned)world_draw_error());
        return;
    }
    if (!draw.reported) {
        draw.reported = true;
        log_info("the first hat: model at %08X, %u of %u triangles (state %08X, depth scale "
                 "%.4f for models and %.4f for the world)", (unsigned)hat->model,
                 (unsigned)(count / 3u), (unsigned)HAT_TRIANGLES, (unsigned)state,
                 (double)z_scale, (double)draw.world_z_scale);
    }
}

static void draw_character(const void *obj)
{
    character_t  c;
    world_view_t view;
    float        to_camera[12];
    float        light[3];
    float        nearest = 0.0f;
    uint32_t     world;
    uint32_t     kept;
    uint32_t     i;

    if (!world_draw_ready() || !read_character(obj, &c) ||
        !model_view_read(&view, &nearest, &draw.world_z_scale)) {
        return;
    }
    world = world_draw_world_state();
    if ((world & WORLD_STATE_Z_TEST) == 0u) {
        if (!draw.warned_depth) {
            draw.warned_depth = true;
            log_warning("the world is drawn without a depth test (state %08X), so no hats are "
                        "drawn: they would show through every wall", (unsigned)world);
        }
        return;
    }
    head_light(&c, light);
    model_compose(view.m, c.head, to_camera);
    place_vertices(&c.hat->mesh, to_camera, &view, light, nearest);
    kept = model_keep(c.hat->mesh.index, c.hat->mesh.index_count, draw.depth,
                    c.hat->mesh.vertex_count, nearest, draw.kept);
    for (i = 0; i < kept; ++i) {
        draw.vertices[i] = draw.projected[draw.kept[i]];
    }
    if (kept > 0u) {
        submit(world, kept, c.hat, view.z_scale);
    }
}

/* fx_thingDraw: the original first, always, then the hat. The fourth argument is what
 * bapthing_dispatch answered, 0 when the thing was culled and nothing was drawn. */
static void __cdecl hook_thing_draw(void *obj, const float *pose, int32_t mode, int32_t drawn)
{
    ((model_thing_draw_fn_t)draw.detour.original)(obj, pose, mode, drawn);
    if (mode != 0 || drawn == 0 || obj == NULL) {
        return;
    }
    santa_hats_poll();
    if (santa_hats_live() && !draw.failed) {
        draw_character(obj);
    }
}

bool hat_draw_install(void)
{
    uintptr_t target = model_view_thing_draw();

    if (target == 0u || !detour_install(&draw.detour, target, (const void *)hook_thing_draw,
                                        MODEL_THING_DRAW_PROLOGUE)) {
        log_error("the detour on fx_thingDraw at %08X could not be placed, so no hats are drawn",
                  (unsigned)target);
        return false;
    }
    log_info("fx_thingDraw at %08X goes through santa_hats (%s)", (unsigned)target,
             draw.detour.chained ? "in front of a hook already there" : "the first hook on it");
    return true;
}

void hat_draw_reset_report(void)
{
    draw.reported = false;
}
