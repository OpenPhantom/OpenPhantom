/* sky_source.c: see sky_source.h. */
#include "sky_source.h"

#include "sky_cube.h"
#include "sky_fog.h"
#include "sky_procedural.h"
#include "sky_reach.h"
#include "sky_texture.h"

#include "common/ini.h"
#include "common/logging.h"
#include "common/text.h"

#include <windows.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define SECTION "editor_b3d_compatibility"

/* Code defaults, the same numbers the shipped engine_fixes.ini writes: the level's own sky, which
 * for a level of the game's own is no sky at all, so a settings file that predates the keys
 * leaves the game as it was. */
#define SKY_DEFAULT       SKY_PROCEDURAL_NONE
#define VARIATION_DEFAULT SKY_PROCEDURAL_VARIATION_MIN
/* All the way round, as the editor's own skies are: with the camera looking down, a sky that stops
 * at eye level is hardly seen. */
#define REACH_DEFAULT     SKY_REACH_MAX_DEG

/* How often the panel's settings are read again. The panel writes them the moment a row changes,
 * and a second is as long as a choice should take to show. */
#define POLL_INTERVAL_MS 1000u

typedef enum shown {
    SHOWN_NONE = 0,
    SHOWN_LEVEL,
    SHOWN_MADE
} shown_t;

static struct {
    sky_data_t               level;          /* what the level carries, kept for the whole level */
    bool                     level_has;
    sky_data_t               made;           /* the last sky made here, kept while it may be shown */
    bool                     made_has;
    sky_procedural_request_t made_for;       /* what `made` was made from */
    uint32_t                 style;          /* the panel's settings, as last read */
    uint32_t                 variation;
    uint32_t                 reach;          /* degrees below eye level, 0 to SKY_REACH_MAX_DEG */
    ULONGLONG                last_poll;
    bool                     polled;
    bool                     stale;          /* the cube is to be filled again on the next frame */
    bool                     device_failed;  /* the engine's texture calls did not resolve */
    shown_t                  shown;
    sky_cube_texture_t       texture[SKY_FACE_COUNT];
    char                     described[48];
} source;

static void read_settings(void)
{
    int32_t  style = ini_read_int(SECTION, "Sky", (int32_t)SKY_DEFAULT);
    int32_t  variation = ini_read_int(SECTION, "SkyVariation", (int32_t)VARIATION_DEFAULT);
    int32_t  reach = ini_read_int(SECTION, "SkyReach", (int32_t)REACH_DEFAULT);
    uint32_t count = sky_procedural_style_count();

    if (style < 0 || (uint32_t)style > count) {
        style = (int32_t)SKY_DEFAULT;     /* a style this build does not have shows the level's own */
    }
    if (variation < (int32_t)SKY_PROCEDURAL_VARIATION_MIN) {
        variation = (int32_t)SKY_PROCEDURAL_VARIATION_MIN;
    }
    if (variation > (int32_t)SKY_PROCEDURAL_VARIATION_MAX) {
        variation = (int32_t)SKY_PROCEDURAL_VARIATION_MAX;
    }
    if (reach < 0) {
        reach = 0;
    }
    if (reach > (int32_t)SKY_REACH_MAX_DEG) {
        reach = (int32_t)SKY_REACH_MAX_DEG;
    }
    if (!source.polled || (uint32_t)style != source.style ||
        (uint32_t)variation != source.variation || (uint32_t)reach != source.reach) {
        source.style = (uint32_t)style;
        source.variation = (uint32_t)variation;
        source.reach = (uint32_t)reach;
        source.stale = true;
        if (source.style == SKY_PROCEDURAL_NONE) {
            log_info("the panel's sky is the level's own");
        } else {
            log_info("the panel's sky is %s, variation %u, coming %u degrees below eye level",
                     sky_procedural_style_name(source.style), (unsigned)source.variation,
                     (unsigned)source.reach);
        }
    }
}

static void poll_settings(void)
{
    ULONGLONG now = GetTickCount64();

    if (source.polled && now - source.last_poll < POLL_INTERVAL_MS) {
        return;
    }
    read_settings();
    source.polled = true;
    source.last_poll = now;
}

/* Every picture off the device and off the cube. */
static void clear_cube(void)
{
    uint32_t i;

    for (i = 0; i < (uint32_t)SKY_FACE_COUNT; ++i) {
        sky_cube_set_texture((sky_face_t)i, NULL, 0u);
        sky_texture_release(source.texture[i]);
        source.texture[i] = NULL;
    }
    source.shown = SHOWN_NONE;
}

/* One face of `data` onto the device and onto the cube. */
static void upload_face(const sky_data_t *data, uint32_t face)
{
    static const char *const FACE_NAME[SKY_FACE_COUNT] = { "north", "east", "south", "west",
                                                           "up", "down" };
    const sky_image_t *image = &data->face[face];

    sky_cube_set_texture((sky_face_t)face, NULL, 0u);
    sky_texture_release(source.texture[face]);
    source.texture[face] = NULL;
    if (image->pixels == NULL) {
        return;     /* a face the author did not paint is not drawn */
    }
    source.texture[face] = sky_texture_upload(image->pixels, image->width, image->height,
                                              FACE_NAME[face]);
    if (source.texture[face] != NULL) {
        sky_cube_set_texture((sky_face_t)face, source.texture[face], image->width);
    }
}

/* The panel's sky for this level, made again only when what it is made from has changed. The fog
 * is read now, on the first frame of the level, after the load has set the level's own. */
static bool make_panel_sky(void)
{
    sky_procedural_request_t want;
    ULONGLONG                started;

    want.style = source.style;
    want.variation = source.variation;
    want.reach_deg = source.reach;
    want.fog_known = sky_fog_colour(&want.fog_rgb);
    if (!want.fog_known) {
        want.fog_rgb = 0u;
    }
    if (source.made_has && want.style == source.made_for.style &&
        want.variation == source.made_for.variation && want.reach_deg == source.made_for.reach_deg &&
        want.fog_known == source.made_for.fog_known && want.fog_rgb == source.made_for.fog_rgb) {
        return true;
    }
    sky_data_free(&source.made);
    source.made_has = false;
    started = GetTickCount64();
    if (!sky_procedural_build(&want, &source.made)) {
        log_warning("the sky %s could not be made", sky_procedural_style_name(want.style));
        return false;
    }
    source.made_has = true;
    source.made_for = want;
    if (want.fog_known) {
        log_info("made the sky %s, variation %u, meeting the fog colour %06X, in %u ms",
                 sky_procedural_style_name(want.style), (unsigned)want.variation,
                 (unsigned)want.fog_rgb, (unsigned)(GetTickCount64() - started));
    } else {
        log_info("made the sky %s, variation %u, without the fog colour, in %u ms",
                 sky_procedural_style_name(want.style), (unsigned)want.variation,
                 (unsigned)(GetTickCount64() - started));
    }
    return true;
}

/* What the cube should show now, onto it. */
static void refill(void)
{
    const sky_data_t *data = NULL;
    shown_t           shown = SHOWN_NONE;
    uint32_t          i;

    clear_cube();
    source.stale = false;
    if (source.style != SKY_PROCEDURAL_NONE && make_panel_sky()) {
        data = &source.made;
        shown = SHOWN_MADE;
    } else if (source.level_has) {
        data = &source.level;
        shown = SHOWN_LEVEL;
    }
    if (data == NULL) {
        return;
    }
    if (!sky_texture_resolve()) {
        source.device_failed = true;     /* said once by the resolve; nothing more is tried */
        return;
    }
    for (i = 0; i < (uint32_t)SKY_FACE_COUNT; ++i) {
        upload_face(data, i);
    }
    source.shown = shown;
}

/* A face the engine let go of, uploaded again from the pixels kept for it. */
static void reload_dropped(void)
{
    const sky_data_t *data = source.shown == SHOWN_MADE ? &source.made : &source.level;
    uint32_t          reloaded = 0;
    uint32_t          i;

    for (i = 0; i < (uint32_t)SKY_FACE_COUNT; ++i) {
        if (source.texture[i] != NULL && !sky_texture_is_loaded(source.texture[i])) {
            upload_face(data, i);
            ++reloaded;
        }
    }
    if (reloaded != 0u) {
        log_info("the device let go of %u of the sky's pictures, and they were uploaded again",
                 (unsigned)reloaded);
    }
}

void sky_source_level_loaded(sky_data_t *level_sky)
{
    sky_data_free(&source.level);
    source.level_has = false;
    if (level_sky != NULL) {
        source.level = *level_sky;            /* the pixels change hands, nothing is copied */
        memset(level_sky, 0, sizeof *level_sky);
        source.level_has = true;
    }
    source.stale = true;                      /* and a made sky is made again for this fog */
}

bool sky_source_frame(void)
{
    if (source.device_failed) {
        return false;
    }
    poll_settings();
    if (source.stale) {
        refill();
    } else if (source.shown != SHOWN_NONE) {
        reload_dropped();
    }
    return source.shown != SHOWN_NONE;
}

const char *sky_source_describe(void)
{
    switch (source.shown) {
    case SHOWN_MADE:
        text_format(source.described, sizeof source.described, "%s, variation %u",
                    sky_procedural_style_name(source.made_for.style),
                    (unsigned)source.made_for.variation);
        return source.described;
    case SHOWN_LEVEL:
        return "the level's own";
    case SHOWN_NONE:
    default:
        return "none";
    }
}
