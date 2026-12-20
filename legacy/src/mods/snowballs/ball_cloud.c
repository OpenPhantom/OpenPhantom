/* ball_cloud.c: see ball_cloud.h. */
#include "ball_cloud.h"

#include "ball_burst.h"
#include "ball_draw.h"
#include "snowballs.h"

#include "common/frame_hook.h"
#include "common/level_clock.h"
#include "common/logging.h"
#include "common/model_view.h"
#include "common/world_draw.h"

#include <stddef.h>
#include <stdint.h>

static struct {
    bool              installed;
    bool              failed;
    bool              seen;       /* `view` is this frame's */
    world_view_t      view;
    ball_bursts_t     bursts;
    world_tl_vertex_t vertices[BALL_BURST_VERTICES];
} cloud;

/* Alpha blended, depth tested against the world, no depth writes, the world's fog, no texture. */
static void draw_burst(const ball_burst_t *burst, uint32_t world)
{
    uint32_t count = ball_burst_build(burst, &cloud.view, cloud.vertices);
    uint32_t state = WORLD_STATE_ALWAYS | WORLD_STATE_BLEND | WORLD_STATE_Z_TEST |
                     (world & WORLD_STATE_FOG);
    void    *texture;
    uint32_t before;
    uint32_t i;

    if (count == 0u) {
        return;
    }
    for (i = 0; i < count; ++i) {
        cloud.vertices[i].diffuse = world_draw_colour(cloud.vertices[i].diffuse);
    }
    texture = world_draw_unbind();
    before  = world_draw_apply_state(state);
    if (!world_draw_triangles(cloud.vertices, count, WORLD_DRAW_CLIPPED)) {
        cloud.failed = true;
        log_error("DrawPrimitive refused a burst of snow with %08X, so none is drawn until the "
                  "game is restarted", (unsigned)world_draw_error());
    }
    (void)world_draw_apply_state(before);
    world_draw_rebind(texture);
}

static void on_frame(void)
{
    bool     seen = cloud.seen;
    float    seconds = level_clock_step();
    uint32_t world;
    uint32_t i;

    cloud.seen = false;
    snowballs_poll();
    if (!ball_burst_any(&cloud.bursts)) {
        return;
    }
    ball_burst_step(&cloud.bursts, seconds);
    if (!seen || cloud.failed || !snowballs_live() || !world_draw_ready()) {
        return;
    }
    world = world_draw_world_state();
    if ((world & WORLD_STATE_Z_TEST) == 0u) {
        return;         /* ball_draw.c has said so */
    }
    for (i = 0; i < BALL_BURST_MOST && !cloud.failed; ++i) {
        draw_burst(&cloud.bursts.burst[i], world);
    }
}

bool ball_cloud_install(void)
{
    if (!level_clock_resolve()) {
        log_warning("the pause flags did not resolve, so there are no bursts of snow");
        return false;
    }
    if (!frame_hook_add_before(on_frame)) {
        log_warning("the frame hook could not be placed, so there are no bursts of snow");
        return false;
    }
    (void)level_clock_use_frame_delta();
    cloud.installed = true;
    return true;
}

void ball_cloud_note_world(void)
{
    if (!cloud.seen && cloud.installed) {
        cloud.seen = model_view_read(&cloud.view, NULL, NULL);
    }
}

void ball_cloud_start(const float at[3], float size)
{
    float light[3];

    ball_draw_light(light);
    ball_burst_start(&cloud.bursts, at, light, size);
}
