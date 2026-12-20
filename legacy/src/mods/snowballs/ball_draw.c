/* ball_draw.c: see ball_draw.h. */
#include "ball_draw.h"

#include "ball_cloud.h"
#include "ball_impact.h"
#include "ball_models.h"
#include "ball_shape.h"
#include "ball_sites.h"
#include "snowballs.h"

#include "common/detour.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/model_frame.h"
#include "common/model_records.h"
#include "common/model_view.h"
#include "common/world_draw.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define MESH_VERTICES_MOST 256u

/* A model fading away under this, or coming apart, shows no ball. */
#define ALPHA_LEAST        0.5f

/* The light on a grenade whose mesh carries no lit colours. */
#define UNLIT_LIGHT        0.75f

static const float SNOW[3] = { 250.0f, 250.0f, 250.0f };

static struct {
    detour_t          detour;
    bool              failed;
    bool              reported;
    bool              warned_depth;
    float             light[3];          /* on the ball being drawn */
    float             thrown_light[3];   /* on the last one in flight */
    ball_mesh_t       mesh;
    uint32_t          lit[MESH_VERTICES_MOST];
    float             depth[BALL_VERTICES];
    world_tl_vertex_t projected[BALL_VERTICES];
    uint16_t          kept[BALL_INDICES];
    world_tl_vertex_t vertices[BALL_INDICES];
} draw = { .thrown_light = { 1.0f, 1.0f, 1.0f } };

/* The kind of the shot this object is the body of, or 0 (a blaster bolt, which nothing here
 * asks about) when it is no shot's. The shot has to name the object back. */
static uint32_t shot_kind_of(const void *obj)
{
    uint32_t owner = 0;
    uint32_t body = 0;
    uint32_t kind = 0;

    if (!memory_try_read((uintptr_t)obj + OBJ_OWNER, &owner, sizeof owner) || owner == 0u ||
        !memory_try_read(owner + SHOT_BODY, &body, sizeof body) ||
        body != (uint32_t)(uintptr_t)obj ||
        !memory_try_read(owner + SHOT_KIND, &kind, sizeof kind)) {
        return 0u;
    }
    return kind;
}

/* The average light the engine put on the mesh this frame. */
static void read_light(const rd_thing_t *thing, const ball_spot_t *spot)
{
    uint32_t array = thing->colours[spot->colour_slot];

    if (array == 0u || spot->vertex_count > MESH_VERTICES_MOST ||
        !memory_try_read(array, draw.lit, spot->vertex_count * sizeof draw.lit[0]) ||
        !model_light(draw.lit, spot->vertex_count, draw.light)) {
        draw.light[0] = UNLIT_LIGHT;
        draw.light[1] = UNLIT_LIGHT;
        draw.light[2] = UNLIT_LIGHT;
    }
}

/* Neither the mesh nor any node from it to the root is hidden. A hero's model carries every weapon
 * and hides all but the one in the hand. */
static bool shown(const rd_thing_t *thing, const ball_spot_t *spot)
{
    int32_t  hidden = 0;
    uint32_t i;

    for (i = 0; i < spot->chain_count; ++i) {
        if (!memory_try_read(thing->node_hidden + spot->chain[i] * sizeof hidden, &hidden,
                             sizeof hidden) || hidden != 0) {
            return false;
        }
    }
    return memory_try_read(thing->mesh_hidden + spot->mesh * sizeof hidden, &hidden,
                           sizeof hidden) && hidden == 0;
}

/* The object's model and the grenades on it, or NULL when it shows none. */
static const ball_model_t *grenades_on(const void *obj, rd_thing_t *thing)
{
    const ball_model_t *model;
    uint32_t            pointer = 0;

    if (!memory_try_read((uintptr_t)obj + BAP_OBJ_THING, &pointer, sizeof pointer) ||
        !memory_try_read(pointer, thing, sizeof *thing) || thing->type != RD_THING_MODEL ||
        !(thing->alpha >= ALPHA_LEAST) || thing->dissolve != 0.0f) {
        return NULL;
    }
    model = ball_models_find(thing->model);
    return (model != NULL && model->spot_count > 0u) ? model : NULL;
}

/* Every vertex of the ball into the camera, coloured and projected; one nearer than `nearest`
 * says so in its depth and its triangles are left out. */
static void place_vertices(const ball_spot_t *spot, const float to_camera[12],
                           const world_view_t *view, float nearest)
{
    uint32_t i;

    for (i = 0; i < BALL_VERTICES; ++i) {
        world_tl_vertex_t *out = &draw.projected[i];
        float              point[3];
        float              p[3];
        float              n[3];
        float              distance;
        float              facing = 0.0f;
        int                k;

        for (k = 0; k < 3; ++k) {
            point[k] = spot->middle[k] + spot->radius * draw.mesh.position[i][k];
        }
        model_transform(to_camera, point, p);
        draw.depth[i] = p[1];
        if (!(p[1] >= nearest) || !world_project(view, p, out)) {
            draw.depth[i] = -1.0f;
            continue;
        }
        distance = sqrtf(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
        if (model_turn(to_camera, draw.mesh.normal[i], n) && distance > 0.0f) {
            facing = -(n[0] * p[0] + n[1] * p[1] + n[2] * p[2]) / distance;
        }
        out->diffuse  = world_draw_colour(0xFF000000u |
                                          model_shade(SNOW, draw.light, facing,
                                                      draw.mesh.tone[i]));
        out->specular = world_fog_specular(view, p[1]);
        out->tu       = 0.0f;
        out->tv       = 0.0f;
    }
}

/* Opaque, depth tested and written, the world's fog, no texture: MODULATE with nothing bound
 * draws the diffuse colour. */
static void submit(uint32_t world, uint32_t count, float radius)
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
        log_error("DrawPrimitive refused a snowball with %08X, so grenades look like grenades "
                  "until the game is restarted", (unsigned)world_draw_error());
    } else if (!draw.reported) {
        draw.reported = true;
        log_info("the first snowball: radius %.3f, %u triangles (state %08X, light %.2f %.2f "
                 "%.2f)", (double)radius, (unsigned)(count / 3u), (unsigned)state,
                 (double)draw.light[0], (double)draw.light[1], (double)draw.light[2]);
    }
}

static void draw_ball(const ball_spot_t *spot, const float matrix[12], const world_view_t *view,
                      float nearest, uint32_t world)
{
    float    to_camera[12];
    uint32_t kept;
    uint32_t i;

    model_compose(view->m, matrix, to_camera);
    place_vertices(spot, to_camera, view, nearest);
    kept = model_keep(draw.mesh.index, BALL_INDICES, draw.depth, BALL_VERTICES, nearest,
                      draw.kept);
    for (i = 0; i < kept; ++i) {
        draw.vertices[i] = draw.projected[draw.kept[i]];
    }
    if (kept > 0u) {
        submit(world, kept, spot->radius);
    }
}

/* Every grenade on the object that shows. `thrown` is an object in flight, whose light the burst
 * it ends in takes. */
static void cover_object(const void *obj, bool thrown)
{
    rd_thing_t          thing;
    const ball_model_t *model = grenades_on(obj, &thing);
    world_view_t        view;
    float               nearest = 0.0f;
    uint32_t            world;
    uint32_t            i;

    if (model == NULL || !world_draw_ready() || !model_view_read(&view, &nearest, NULL)) {
        return;
    }
    world = world_draw_world_state();
    if ((world & WORLD_STATE_Z_TEST) == 0u) {
        if (!draw.warned_depth) {
            draw.warned_depth = true;
            log_warning("the world is drawn without a depth test (state %08X), so no snowballs "
                        "are drawn: they would show through every wall", (unsigned)world);
        }
        return;
    }
    for (i = 0; i < model->spot_count && !draw.failed; ++i) {
        const ball_spot_t *spot = &model->spot[i];
        float              matrix[12];

        if (shown(&thing, spot) &&
            memory_try_read(thing.node_matrices + spot->node_num * RD_MATRIX_SIZE, matrix,
                            sizeof matrix)) {
            read_light(&thing, spot);
            if (thrown) {
                memcpy(draw.thrown_light, draw.light, sizeof draw.thrown_light);
            }
            draw_ball(spot, matrix, &view, nearest, world);
        }
    }
}

/* fx_thingDraw. The fireball of a thermal detonator and the sphere of an energy ball have their
 * meshes hidden by ball_impact.c. The flames round the first are drawn by the original here, so for
 * those two bodies the original is not called. Every other object gets it first, always. */
static void __cdecl hook_thing_draw(void *obj, const float *pose, int32_t mode, int32_t drawn)
{
    model_thing_draw_fn_t original = (model_thing_draw_fn_t)draw.detour.original;
    uint32_t              kind;

    snowballs_poll();
    if (!snowballs_live() || obj == NULL) {
        original(obj, pose, mode, drawn);
        return;
    }
    if (mode == 0) {
        ball_cloud_note_world();
    }
    kind = shot_kind_of(obj);
    if ((kind == SHOT_KIND_FIREBALL || kind == SHOT_KIND_SPHERE) && ball_impact_installed()) {
        return;
    }
    original(obj, pose, mode, drawn);
    if (mode == 0 && drawn != 0 && !draw.failed) {
        cover_object(obj, snowball_kind(kind));
    }
}

bool ball_draw_install(void)
{
    uintptr_t target = model_view_thing_draw();

    ball_shape_build(&draw.mesh);
    if (target == 0u || !detour_install(&draw.detour, target, (const void *)hook_thing_draw,
                                        MODEL_THING_DRAW_PROLOGUE)) {
        log_error("the detour on fx_thingDraw at %08X could not be placed, so there are no "
                  "snowballs", (unsigned)target);
        return false;
    }
    log_info("fx_thingDraw at %08X goes through snowballs (%s)", (unsigned)target,
             draw.detour.chained ? "in front of a hook already there" : "the first hook on it");
    return true;
}

void ball_draw_light(float light[3])
{
    memcpy(light, draw.thrown_light, sizeof draw.thrown_light);
}

void ball_draw_reset_report(void)
{
    draw.reported = false;
}
