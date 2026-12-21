/* snow_cover.c: see snow_cover.h. */
#include "snow_cover.h"

#include "snow_cover_build.h"
#include "snow_indoor.h"
#include "snow_roof.h"
#include "snow_rules.h"
#include "snow_settle.h"

#include "common/level_place.h"
#include "common/logging.h"
#include "common/numeric.h"

#include <windows.h>

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define LEVEL_NAME_MOST     40u

/* The three levels without snow, by name, and by the grid size each was measured at. The size
 * decides only when the name cannot be read. Chip's call for the final level (2026-12-19): it is
 * indoors throughout, and most of its rooms have no ceiling in the level data. */
typedef struct snowless_level {
    const char *stem;
    uint32_t    width;
    uint32_t    height;
    const char *why;
} snowless_level_t;

static const snowless_level_t SNOWLESS[] = {
    { "fedship", 232u, 170u, "the Trade Federation ship is indoors throughout" },
    { "gunga",   145u,  94u, "Otoh Gunga is under water" },
    { "final",   190u, 114u, "the final level is indoors throughout" }
};

/* A build does this much a frame and carries on in the next. */
#define BUILD_BUDGET_MS     4.0
/* The flakes fade out and back in over this many seconds as the player goes under a roof and
 * out again, so stepping through a door is not a hard cut. */
#define FADE_SECONDS        0.5f

static struct {
    snow_world_key_t key;
    bool             keyed;
    bool             gated;
    bool             building;
    bool             failed;
    bool             snap;          /* the next fade goes straight to its target */
    bool             sheltered;     /* the player is under a roof */
    int              level;         /* the level table's row, -1 when the name did not read */
    char             name[LEVEL_NAME_MOST];
    uint8_t         *indoor;        /* painted cells, a bit each, or NULL */
    float            fade;
    ULONGLONG        last_tick;
} cover = { { 0 }, false, false, false, false, true, false, -1, { 0 }, NULL, 1.0f, 0 };

bool snow_cover_resolve(void)
{
    (void)level_place_resolve();
    return true;
}

static void decide(const snow_world_key_t *key)
{
    bool   named = level_place_name(&cover.level, cover.name, sizeof cover.name);
    size_t i;

    cover.gated = false;
    if (!named) {
        cover.level = -1;
    }
    for (i = 0; i < sizeof SNOWLESS / sizeof SNOWLESS[0]; ++i) {
        bool match = named ? strcmp(cover.name, SNOWLESS[i].stem) == 0
                           : key->width == SNOWLESS[i].width &&
                             key->height == SNOWLESS[i].height;

        if (match) {
            cover.gated = true;
            log_info("level %s: no snow here, %s (told by its %s)",
                     named ? cover.name : SNOWLESS[i].stem, SNOWLESS[i].why,
                     named ? "name" : "grid, the name did not read");
            return;
        }
    }
    if (!named) {
        memcpy(cover.name, "unnamed", sizeof "unnamed");
    }
    log_info("level %s: snow falls; indexing the roofs of its %ux%u cells", cover.name,
             (unsigned)key->width, (unsigned)key->height);
}

/* The level's painted interiors as a bit a cell, said once per level. */
static void paint(const snow_world_key_t *key)
{
    const snow_indoor_run_t *runs;
    uint32_t                 count = 0;
    snow_indoor_paint_t      result;

    if (cover.level < 0) {
        log_info("level %s: painted indoor areas are not used, the level's name did not read",
                 cover.name);
        return;
    }
    runs = snow_indoor_table(&count);
    cover.indoor = (uint8_t *)malloc(snow_indoor_bytes(key->width, key->height));
    snow_indoor_paint(runs, count, (uint32_t)cover.level, key->width, key->height, cover.indoor,
                      &result);
    log_info("level %s: %u painted indoor cells apply, from %u runs; %u cut to the grid, %u "
             "refused", cover.name, (unsigned)result.cells, (unsigned)result.runs,
             (unsigned)result.clipped, (unsigned)result.refused);
}

static void carry_build(void)
{
    const snow_build_stats_t *stats;
    snow_build_result_t       result = snow_cover_build_step(BUILD_BUDGET_MS);

    if (result == SNOW_BUILD_WORKING) {
        return;
    }
    cover.building = false;
    cover.snap     = true;
    stats = snow_cover_build_stats();
    if (result == SNOW_BUILD_FAILED) {
        cover.failed = true;
        log_warning("level %s: the roof index could not be built, so floors are not masked and "
                    "the flakes fade while a roof is over the player", cover.name);
        return;
    }
    log_info("level %s: roof index built from %u slots, %u faces, %u roofs; %u of %u upward "
             "floors are covered, %u of them by painted cells; %.1f ms over %u frames",
             cover.name, (unsigned)stats->slots, (unsigned)stats->faces,
             (unsigned)stats->roofs, (unsigned)stats->covered, (unsigned)stats->floors,
             (unsigned)stats->painted, stats->milliseconds, (unsigned)stats->frames);
}

/* Whether the player at `at` is indoors: a roof 0.3 to 8 units over, the test the floors use, or
 * a painted cell. With no index, the one cell the fallback reads. */
static bool indoors(const float at[3])
{
    const snow_roof_index_t *index = snow_cover_build_index();

    if (snow_indoor_at(cover.indoor, cover.key.width, cover.key.height, at[0], at[1])) {
        return true;
    }
    if (index != NULL) {
        return snow_roof_above(index, at[0], at[1], at[2], SNOW_ROOF_CLEARANCE,
                               SNOW_ROOF_REACH);
    }
    return cover.failed && snow_cover_column_roofed(&cover.key, at);
}

/* The flakes go while the player is indoors. The player is the view's anchor; without it, the
 * fallback asks about the eye as it always has, and an index that stands lets each flake answer
 * for itself. */
static void carry_fade(const float eye[3])
{
    ULONGLONG now = GetTickCount64();
    float     seconds = (cover.last_tick == 0u) ? 0.0f
                                                : (float)(now - cover.last_tick) / 1000.0f;
    float     player[3];
    bool      known = level_place_anchor(player) && numeric_is_finite(player[0]) &&
                      numeric_is_finite(player[1]) && numeric_is_finite(player[2]);
    float     target = 1.0f;

    if (known) {
        target = indoors(player) ? 0.0f : 1.0f;
    } else if (cover.failed) {
        target = snow_cover_column_roofed(&cover.key, eye) ? 0.0f : 1.0f;
    }
    cover.sheltered = target < 1.0f;
    cover.last_tick = now;
    cover.fade = cover.snap ? target
                            : snow_fade_toward(cover.fade, target, seconds, FADE_SECONDS);
    cover.snap = false;
}

void snow_cover_frame(uint32_t world, const float eye[3])
{
    snow_world_key_t key;

    memset(&key, 0, sizeof key);
    if (!snow_cover_read_key(world, &key)) {
        return;
    }
    key.levels = snow_settle_levels();
    if (!cover.keyed || memcmp(&key, &cover.key, sizeof key) != 0) {
        cover.key       = key;
        cover.keyed     = true;
        cover.failed    = false;
        cover.snap      = true;
        cover.last_tick = 0u;
        free(cover.indoor);       /* sized for the last level's grid */
        cover.indoor = NULL;
        decide(&key);
        cover.building = !cover.gated;
        if (cover.building) {
            paint(&key);
            snow_cover_build_start(&key, cover.indoor);
        } else {
            snow_cover_build_free();
        }
    }
    if (cover.building) {
        carry_build();
    }
    if (!cover.gated && !cover.building) {
        carry_fade(eye);
    }
}

bool snow_cover_holds(void)
{
    return cover.keyed && (cover.gated || cover.building);
}

bool snow_cover_stands(void)
{
    return cover.keyed && !cover.gated && !cover.building;
}

bool snow_cover_player_sheltered(void)
{
    return cover.sheltered;
}

bool snow_cover_floor_covered(const void *face)
{
    return snow_cover_build_covered((uint32_t)(uintptr_t)face);
}

bool snow_cover_flake_sheltered(float x, float y, float z)
{
    const snow_roof_index_t *index = snow_cover_build_index();

    return snow_indoor_at(cover.indoor, cover.key.width, cover.key.height, x, y) ||
           (index != NULL && snow_roof_above(index, x, y, z, 0.0f, SNOW_ROOF_REACH));
}

float snow_cover_flake_fade(void)
{
    return cover.fade;
}
