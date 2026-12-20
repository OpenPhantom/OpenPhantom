/* snowmen.c: see snowmen.h. The install, the switch and the drawing. */
#include "snowmen.h"

#include "snowman_light.h"
#include "snowman_shape.h"
#include "snowman_spots.h"

#include "common/detour.h"
#include "common/frame_hook.h"
#include "common/host_image.h"
#include "common/ini_switch.h"
#include "common/level_place.h"
#include "common/logging.h"
#include "common/model_frame.h"
#include "common/model_view.h"
#include "common/solid_draw.h"
#include "common/world_draw.h"

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define RADIANS      0.017453293f

/* Further away than this he is left out, and past the other one drawn with fewer triangles. */
#define SEEN_FROM    60.0f
#define NEAR_FROM    13.0f

/* As far as any part of him is from his middle. */
#define REACH        0.6f
#define MIDDLE_Z     0.4f

/* Every fourth one is the same size and wears the same scarf. */
#define KINDS        4u

static const float SIZES[KINDS] = { 1.0f, 0.88f, 1.1f, 0.95f };

/* Snow, coal, carrot, wood, and the scarf, whose row is the kind's own. */
static const float PAINT[SNOWMAN_PAINTS][3] = {
    { 250.0f, 250.0f, 252.0f }, { 26.0f, 24.0f, 28.0f }, { 240.0f, 120.0f, 22.0f },
    { 96.0f, 62.0f, 36.0f }, { 0.0f, 0.0f, 0.0f }
};
static const float SCARVES[KINDS][3] = {
    { 206.0f, 24.0f, 34.0f }, { 20.0f, 128.0f, 56.0f }, { 38.0f, 92.0f, 206.0f },
    { 206.0f, 24.0f, 34.0f }
};

typedef struct shape {
    uint32_t       count;
    solid_vertex_t vertex[SNOWMAN_VERTICES_MOST];
} shape_t;

static struct {
    bool              tried;
    bool              failed;
    bool              reported;
    bool              drawn;              /* this frame's are */
    ini_switch_t      on;
    detour_t          detour;
    shape_t           near;
    shape_t           far;
    world_tl_vertex_t vertices[SNOWMAN_VERTICES_MOST];
} snowmen = { .on = { .section = "snowmen", .key = "Snowmen" } };

static bool live(void)
{
    if (ini_switch_poll(&snowmen.on)) {
        log_info(snowmen.on.on ? "Snowmen=1: snowmen from the next frame"
                               : "Snowmen=0: no snowmen, the hook only forwards to the engine");
        snowmen.reported = false;
    }
    return snowmen.on.on && !snowmen.failed;
}

/* How far in front of the eye he is. False when he is behind it, past an edge of the picture, too
 * far or wholly in the fog. */
static bool in_sight(const solid_eye_t *eye, const snowman_spot_t *spot, float *away)
{
    const world_view_t *view = &eye->view;
    const float         middle[3] = { spot->at[0], spot->at[1], spot->at[2] + MIDDLE_Z };
    float               p[3];
    float               wide;

    model_transform(view->m, middle, p);
    wide  = fmaxf(p[1], 0.0f) * view->centre_x / fmaxf(view->focal, 1.0f);
    *away = p[1];
    /* The edge of the picture leans, so past it is a little further than the reach. */
    return p[1] > -REACH && p[1] < SEEN_FROM && fabsf(p[0]) < wide + 2.0f * REACH &&
           !(view->vertex_fog && p[1] - REACH > view->fog_far);
}

static void stand(const snowman_spot_t *spot, float size, float matrix[12])
{
    float c = cosf((float)spot->turn * RADIANS) * size;
    float s = sinf((float)spot->turn * RADIANS) * size;

    memset(matrix, 0, 12u * sizeof matrix[0]);
    matrix[0] = c;
    matrix[1] = s;
    matrix[3] = -s;
    matrix[4] = c;
    matrix[8] = size;
    memcpy(&matrix[9], spot->at, sizeof spot->at);
}

/* False when the device refused him. */
static bool draw_one(const solid_eye_t *eye, const snowman_spot_t *spot, uint32_t kind, float away)
{
    const shape_t *shape = (away < NEAR_FROM) ? &snowmen.near : &snowmen.far;
    float          palette[SNOWMAN_PAINTS][3];
    solid_look_t   look = { .paints = SNOWMAN_PAINTS };
    float          matrix[12];
    uint32_t       count;

    if (!snowman_light(spot->corner, look.light)) {
        return true;
    }
    memcpy(palette, PAINT, sizeof palette);
    memcpy(palette[SNOWMAN_SCARF], SCARVES[kind], sizeof palette[0]);
    look.palette = (const float (*)[3])palette;
    stand(spot, SIZES[kind], matrix);
    count = solid_draw_place(eye, matrix, shape->vertex, shape->count, &look, snowmen.vertices);
    return solid_draw_submit(eye, snowmen.vertices, count);
}

static void draw_all(void)
{
    const snowman_spot_t *spots;
    solid_eye_t           eye;
    char                  level[16];
    int                   row = 0;
    uint32_t              count = 0;
    uint32_t              shown = 0;
    uint32_t              i;

    if (!level_place_name(&row, level, sizeof level)) {
        return;
    }
    spots = snowman_spots_of(level, &count);
    if (spots == NULL || !solid_draw_begin(&eye)) {
        return;
    }
    for (i = 0; i < count; ++i) {
        float corner[3];
        float away;

        if (!in_sight(&eye, &spots[i], &away) || !snowman_corner(spots[i].corner, corner) ||
            !snowman_spot_fits(&spots[i], corner)) {
            continue;
        }
        if (!draw_one(&eye, &spots[i], i % KINDS, away)) {
            snowmen.failed = true;
            log_error("DrawPrimitive refused a snowman with %08X, so there are none until the "
                      "game is restarted", (unsigned)world_draw_error());
            return;
        }
        ++shown;
    }
    if (shown > 0u && !snowmen.reported) {
        snowmen.reported = true;
        log_info("the first snowmen: %s, %u of its %u in sight", level, (unsigned)shown,
                 (unsigned)count);
    }
}

/* The engine calls this for every object of the frame. They are drawn at the first call, with the
 * frame's camera set and before anything the world is seen through, smoke and glass, is drawn. */
static void __cdecl hook_thing_draw(void *obj, const float *pose, int32_t mode, int32_t drawn)
{
    if (mode == 0 && !snowmen.drawn) {
        snowmen.drawn = true;
        if (live()) {
            draw_all();
        }
    }
    ((model_thing_draw_fn_t)snowmen.detour.original)(obj, pose, mode, drawn);
}

static void on_frame(void)
{
    snowmen.drawn = false;
}

static bool build(void)
{
    bool near = false;
    bool far = false;

    snowmen.near.count = snowman_shape_build(true, snowmen.near.vertex, &near);
    snowmen.far.count  = snowman_shape_build(false, snowmen.far.vertex, &far);
    return near && far;
}

void snowmen_install(void)
{
    uintptr_t target;

    if (snowmen.tried) {
        return;
    }
    snowmen.tried = true;
    log_init("snowmen", false);
    if (!host_image_resolve()) {
        log_error("no 32-bit host image, so no snowmen");
        return;
    }
    if (!world_draw_resolve() || !model_view_resolve() || !level_place_resolve() ||
        !snowman_light_resolve()) {
        log_warning("a location the snowmen need did not resolve, nothing is installed");
        return;
    }
    if (!build()) {
        log_error("the snowman does not fit his buffer, so there are none");
        return;
    }
    if (!frame_hook_add(on_frame)) {
        log_warning("the frame hook could not be placed, so there are no snowmen");
        return;
    }
    target = model_view_thing_draw();
    if (!detour_install(&snowmen.detour, target, (const void *)hook_thing_draw,
                        MODEL_THING_DRAW_PROLOGUE)) {
        log_error("the detour on fx_thingDraw at %08X could not be placed, so there are no "
                  "snowmen", (unsigned)target);
        return;
    }
    log_info("installed: fx_thingDraw at %08X goes through snowmen (%s), %u and %u triangles. "
             "This machine's own picture, in a session too; off unless [snowmen] Snowmen=1, read "
             "again about once a second", (unsigned)target,
             snowmen.detour.chained ? "in front of a hook already there" : "the first hook on it",
             (unsigned)(snowmen.near.count / 3u), (unsigned)(snowmen.far.count / 3u));
}
