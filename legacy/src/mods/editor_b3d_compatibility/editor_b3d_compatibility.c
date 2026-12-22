/* editor_b3d_compatibility.c: see editor_b3d_compatibility.h.
 *
 * The shape of a frame, and of a level load:
 *
 *   level load    the engine opens a level file; this reads the trailer off the end of that same
 *                 file and hands sky_source.c whatever sky it carries. No frame is being drawn at
 *                 that point, so nothing reaches the device here.
 *   every frame   inside the world pass: sky_source.c reads the developer panel's settings about
 *                 once a second, fills the cube when something changed, and the sky is drawn.
 *
 * The counters exist because a sky that is never drawn and a sky that was never asked for look
 * the same on the screen. Both are reported per level.
 */
#include "editor_b3d_compatibility.h"

#include "b3d_trailer.h"
#include "level_watch.h"
#include "sky_camera.h"
#include "sky_cube.h"
#include "sky_data.h"
#include "sky_fog.h"
#include "sky_source.h"
#include "sky_texture.h"
#include "world_pass.h"

#include "common/host_image.h"
#include "common/ini.h"
#include "common/level_place.h"
#include "common/logging.h"

#include <stdbool.h>
#include <stdint.h>

#define SECTION "editor_b3d_compatibility"

/* How many quads the sky is cut into along each edge of a face. One is a flat face, which is all
 * a picture needs; the engine's own near plane is what the cut against it handles, not this. */
#define FACE_GRID 2u

static struct {
    bool     installed;
    uint32_t frames_drawn;
    uint32_t frames_without_camera;
} state;

static void report(void)
{
    if (state.frames_drawn != 0u || state.frames_without_camera != 0u) {
        log_info("the level just left drew its sky (%s at the end) in %u frames, and in %u more "
                 "had no camera to draw it with", sky_source_describe(),
                 (unsigned)state.frames_drawn, (unsigned)state.frames_without_camera);
    }
    state.frames_drawn = 0;
    state.frames_without_camera = 0;
}

/* Inside the world pass, once a frame. */
static void draw_sky(void)
{
    sky_view_t view;

    if (!sky_source_frame()) {
        return;
    }
    if (!sky_camera_frame(&view)) {
        ++state.frames_without_camera;
        return;
    }
    (void)sky_cube_draw(&view);
    sky_texture_release_binding();   /* or the level's next face is drawn with the sky on it */
    ++state.frames_drawn;
}

/* Every level load, with the path the engine opened. */
static void on_level(const char *path, bool loaded)
{
    b3d_trailer_t  trailer;
    sky_data_t     carried;
    const uint8_t *block = NULL;
    uint32_t       size = 0;
    bool           has = false;

    report();
    if (loaded && path != NULL && b3d_trailer_read(path, &trailer)) {
        if (b3d_trailer_block(&trailer, SKY_DATA_TAG, &block, &size) &&
            sky_data_read(block, size, &carried)) {
            has = true;
            log_info("this level carries a sky of its own");
        }
        b3d_trailer_free(&trailer);
    }
    sky_source_level_loaded(has ? &carried : NULL);
}

void editor_b3d_compatibility_install(void)
{
    sky_cube_settings_t shape;

    if (state.installed) {
        return;
    }
    log_init(SECTION, false);
    if (!host_image_resolve()) {
        log_error("no 32-bit host image, nothing patched");
        return;
    }
    if (!ini_read_bool(SECTION, "Enabled", true)) {
        log_info("Enabled=0, so no level's sky is read, the panel's Sky row does nothing, and "
                 "nothing is patched");
        return;
    }
    state.installed = true;

    if (!sky_camera_resolve()) {
        return;
    }
    (void)level_place_resolve(); /* without it every level has the sky they share */
    (void)sky_fog_resolve();     /* without it a made sky simply does not meet the fog */
    shape.grid = FACE_GRID;
    sky_cube_build(&shape);
    if (!level_watch_install(&on_level)) {
        return;
    }
    if (!world_pass_install(&draw_sky)) {
        return;
    }
    log_info("ready: a level that carries a sky shows it, and the panel's Sky row can show one "
             "of the made skies in any level");
}
