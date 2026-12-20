/* snow_flakes.c: see snow_flakes.h. */
#include "snow_flakes.h"

#include "snow_cover.h"
#include "snow_field.h"
#include "snow_footprints.h"
#include "snow_rules.h"
#include "snow_settle.h"

#include "common/frame_hook.h"
#include "common/level_clock.h"
#include "common/logging.h"
#include "common/numeric.h"
#include "common/world_draw.h"
#include "common/world_project.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* A flake's opacity before the fades, and its colour before gamma. */
#define FLAKE_ALPHA        0.85f
#define FLAKE_RGB          0x00FFFFFFu

/* The largest flake in pixels on a picture 1080 lines high, scaled with the picture's height and
 * with FlakeSize, never under one and a half pixels and never over sixteen at FlakeSize 1. */
#define FLAKE_MOST_PIXELS  4.0f
#define REFERENCE_LINES    1080.0f
#define FLAKE_LEAST_MOST   1.5f
#define FLAKE_MOST_CEILING 16.0f

/* Any fixed number does; this one is the date the mode was written for. */
#define FIELD_SEED         0x20261225u

static struct {
    bool                   installed;
    bool                   world_drawn;
    bool                   seeded;
    bool                   failed;
    bool                   reported;
    bool                   warned_depth;
    float                  step;          /* this frame's gated step, 0 until it is taken */
    snow_frame_t           frame;
    snow_field_t           field;
    world_tl_vertex_t      vertices[SNOW_FIELD_MAX_FLAKES * 6u];
} flakes;

/* The camera this frame's world was drawn with, and the projection's cells as they stand. The
 * flakes are installed only when every one of those cells resolved. */
static void read_view(world_view_t *view)
{
    memcpy(view->m, flakes.frame.view, sizeof view->m);
    (void)world_project_read(view);
}

static uint32_t build_quads(const world_view_t *view)
{
    float    lines = view->clip_bottom - view->clip_top;
    float    size = snow_mode_flake_size();
    float    most = size * numeric_clamp(FLAKE_MOST_PIXELS * lines / REFERENCE_LINES,
                                         FLAKE_LEAST_MOST, FLAKE_MOST_CEILING);
    float    far_cull = view->vertex_fog ? view->fog_far : 0.0f;
    uint32_t rgb = world_draw_colour(0xFF000000u | FLAKE_RGB) & 0x00FFFFFFu;
    uint32_t shown = snow_ramp_count(flakes.field.count,
                                     snow_settle_flake_factor(snow_mode_settle()));
    float    alpha = FLAKE_ALPHA * snow_cover_flake_fade();
    uint32_t count = 0;
    uint32_t i;

    /* Settling draws the first flakes of the field and leaves the rest out, so the snow
     * thickens without the field being scattered again. */
    if (!(alpha > 0.0f)) {
        return 0u;          /* the player is indoors and the flakes have faded out */
    }
    for (i = 0; i < shown; ++i) {
        const snow_flake_t *flake = &flakes.field.flakes[i];

        /* A flake under a roof does not fall; the cell's highest roof refuses most at once. */
        if (snow_cover_flake_sheltered(flake->x, flake->y, flake->z)) {
            continue;
        }
        count += snow_flake_quad(view, flake, flakes.frame.eye, far_cull, alpha, most, size,
                                 rgb, &flakes.vertices[count]);
    }
    return count;
}

/* Alpha blended, depth tested against the world, no depth writes, and the fog of the world's own
 * word so the flakes fade into it as the world does. No texture: MODULATE with nothing bound
 * draws the diffuse colour, as the engine's own flat quads do with their 0x9200. */
static void draw_quads(uint32_t world, uint32_t count)
{
    uint32_t state = WORLD_STATE_ALWAYS | WORLD_STATE_BLEND | WORLD_STATE_Z_TEST |
                     (world & WORLD_STATE_FOG);
    void    *texture = world_draw_unbind();
    uint32_t before = world_draw_apply_state(state);
    bool     drawn = world_draw_triangles(flakes.vertices, count, WORLD_DRAW_UNCLIPPED);

    (void)world_draw_apply_state(before);
    world_draw_rebind(texture);
    if (!drawn) {
        flakes.failed = true;
        log_error("DrawPrimitive refused the falling snow with %08X, so no more snow falls "
                  "until the game is restarted", (unsigned)world_draw_error());
        return;
    }
    if (!flakes.reported) {
        flakes.reported = true;
        log_info("falling snow: the first frame drew %u of %u flakes (state %08X, gamma %s)",
                 (unsigned)(count / 6u), (unsigned)flakes.field.count, (unsigned)state,
                 (*world_draw_layer()->gamma_on != 0) ? "on" : "off");
    }
}

static void on_frame(void)
{
    bool        drawn = flakes.world_drawn;
    uint32_t    world;
    uint32_t    wanted;
    uint32_t    count;
    world_view_t view;

    flakes.world_drawn = false;
    snow_mode_poll();
    snow_footprints_frame();
    if (!drawn || flakes.failed || !snow_mode_live() || !world_draw_ready()) {
        return;
    }
    world = world_draw_world_state();
    if ((world & WORLD_STATE_Z_TEST) == 0u) {
        if (!flakes.warned_depth) {
            flakes.warned_depth = true;
            log_warning("the world is drawn without a depth test (state %08X), so no snow falls: "
                        "it would show through every wall", (unsigned)world);
        }
        return;
    }
    wanted = snow_mode_flakes();
    if (!flakes.seeded || flakes.field.count != wanted) {
        snow_field_seed(&flakes.field, wanted, flakes.frame.eye, FIELD_SEED);
        flakes.seeded = true;
    }
    /* FallSpeed scales the step itself, so the fall and the drift change together. */
    snow_field_step(&flakes.field, flakes.frame.eye, flakes.step * snow_mode_fall_speed());
    flakes.step = 0.0f;
    read_view(&view);
    count = build_quads(&view);
    if (count > 0u) {
        draw_quads(world, count);
    }
}

bool snow_flakes_install(void)
{
    if (!frame_hook_add_before(on_frame)) {
        log_warning("the frame hook could not be placed, so no snow falls");
        return false;
    }
    (void)level_clock_use_frame_delta();
    flakes.installed = true;
    return true;
}

float snow_flakes_frame_step(void)
{
    flakes.step = flakes.installed ? level_clock_step() : 0.0f;
    return flakes.step;
}

void snow_flakes_note_world(const snow_frame_t *frame)
{
    flakes.frame       = *frame;
    flakes.world_drawn = true;
}

void snow_flakes_reset(void)
{
    flakes.seeded   = false;
    flakes.reported = false;
}
