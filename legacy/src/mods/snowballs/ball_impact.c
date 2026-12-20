/* ball_impact.c: see ball_impact.h. */
#include "ball_impact.h"

#include "ball_cloud.h"
#include "ball_voice.h"
#include "snowballs.h"

#include "common/detour.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/model_records.h"
#include "common/patch.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* How big a burst is. A grenade hurts everything within 2 units (shot_impact's ring for kind 5);
 * the detonator's fireball is the larger of the two. */
#define GRENADE_SIZE   1.0f
#define THERMAL_SIZE   1.5f

/* The energy ball reaches everyone within 4 units, twice as far as a grenade. */
#define GUNGAN_SIZE    2.0f

/* A grenade's scorch is asked for at its nose or 0.75 under it (shot_groundScorch). A mark
 * further off belongs to something else. */
#define SCORCH_REACH   1.5f

/* The pool holds no more than this many shots a block (0x49D4 bytes of 0x12C), and a new one is
 * put at the head of the list, so a fireball just made is found at once. */
#define SHOTS_WALKED   63u

/* The engine allocates the hidden list with one word per node (rdThing_setModel), and a model's
 * meshes never outnumber its nodes; the fireball has two nodes. */
#define MESHES_MOST    8u

static struct {
    ball_sites_t sites;
    detour_t     ends;
    detour_t     emitter;
    detour_t     scorch;
    detour_t     streak;
    detour_t     gungan;
    bool         gungan_blast;   /* an energy ball that is a snowball is going off */
    bool         installed;
    bool         reported;
    bool         open;        /* shot_ends is running for a snowball */
    bool         large;       /* and it is a thermal detonator */
    bool         went_off;    /* and the engine asked for an effect at its position */
    float        at[3];
} impact;

static bool same_point(const float a[3])
{
    return memcmp(a, impact.at, sizeof impact.at) == 0;
}

static bool near_point(const float a[3])
{
    float dx = a[0] - impact.at[0];
    float dy = a[1] - impact.at[1];
    float dz = a[2] - impact.at[2];

    return dx * dx + dy * dy + dz * dz < SCORCH_REACH * SCORCH_REACH;
}

/* shot_impact starts every effect at the shot's own position, copied whole, and a victim's own
 * effects start at the victim. */
static int32_t __cdecl hook_emitter_spawn(const char *name, float x, float y, float z,
                                          int32_t template_id)
{
    if (impact.open) {
        float at[3] = { x, y, z };

        if (same_point(at)) {
            impact.went_off = true;
            return -1;
        }
    }
    return ((emitter_spawn_fn_t)impact.emitter.original)(name, x, y, z, template_id);
}

static void __cdecl hook_scorch(const float *at, const float *direction, float size,
                                int32_t type)
{
    if (impact.open && at != NULL && near_point(at)) {
        return;
    }
    ((scorch_fn_t)impact.scorch.original)(at, direction, size, type);
}

static void __cdecl hook_streak(int32_t mode, const float *at)
{
    if (impact.open && at != NULL && (mode == STREAK_END || mode == STREAK_WORLD_HIT) &&
        near_point(at)) {
        mode = STREAK_WHITE;
    }
    ((streak_fn_t)impact.streak.original)(mode, at);
}

/* shot_impact's own call to bapsound_playByName, the one sound an impact makes. */
static int32_t __cdecl hook_sound(int32_t cue, const char *name, int32_t *handle, const float *at,
                                  uint32_t flags)
{
    if (impact.open) {
        return ball_voice_play(cue, name, handle, at, flags,
                               impact.large ? BALL_VOICE_BURST_LARGE : BALL_VOICE_BURST);
    }
    return ((play_by_name_fn_t)impact.sites.play_by_name)(cue, name, handle, at, flags);
}

/* The one sound the detonator's own handler plays, when it hits the ground and bounces on. */
static int32_t __cdecl hook_bounce(int32_t cue, const char *name, int32_t *handle,
                                   const float *at, uint32_t flags)
{
    if (snowballs_live()) {
        return ball_voice_play(cue, name, handle, at, flags, BALL_VOICE_BOUNCE);
    }
    return ((play_by_name_fn_t)impact.sites.play_by_name)(cue, name, handle, at, flags);
}

/* The body of the fireball a detonator leaves goes on growing and hurting what it touches, unseen:
 * its meshes are hidden with the flags the engine hides a model's parts with, and they go with the
 * body when the shot is freed. */
static void hide_body(uint32_t body)
{
    uint32_t         pointer = 0;
    rd_thing_t       thing;
    rd_model_t       model;
    static const int32_t HIDDEN[MESHES_MOST] = { 1, 1, 1, 1, 1, 1, 1, 1 };
    uint32_t         count;

    if (!memory_try_read(body + BAP_OBJ_THING, &pointer, sizeof pointer) ||
        !memory_try_read(pointer, &thing, sizeof thing) || thing.type != RD_THING_MODEL ||
        thing.mesh_hidden == 0u || !memory_try_read(thing.model, &model, sizeof model)) {
        return;
    }
    count = model.geosets[0].count;
    if (count > model.node_count) {
        count = model.node_count;
    }
    if (count > MESHES_MOST) {
        count = MESHES_MOST;
    }
    if (count > 0u) {
        (void)memory_try_write(thing.mesh_hidden, HIDDEN, count * sizeof HIDDEN[0]);
    }
}

/* `kind` just made at `at` goes on unseen. */
static void hide_shot(uint32_t wanted, const float at_burst[3])
{
    uint32_t shot = *impact.sites.active_shots;
    uint32_t i;

    for (i = 0; i < SHOTS_WALKED && shot != 0u; ++i) {
        uint32_t kind = 0;
        uint32_t body = 0;
        float    at[3];

        if (!memory_try_read(shot + SHOT_KIND, &kind, sizeof kind) ||
            !memory_try_read(shot + SHOT_BODY, &body, sizeof body) ||
            !memory_try_read(shot + SHOT_POSITION, at, sizeof at)) {
            return;
        }
        if (kind == wanted && memcmp(at, at_burst, sizeof at) == 0) {
            hide_body(body);
            return;
        }
        if (!memory_try_read(shot + SHOT_NEXT, &shot, sizeof shot)) {
            return;
        }
    }
}

/* Runs the original with the window open for this snowball, then puts back whatever window stood
 * around it: a victim's answer can end another shot inside this one. */
static int32_t __cdecl hook_shot_ends(void *shot, int32_t code, void *other)
{
    shot_ends_fn_t original = (shot_ends_fn_t)impact.ends.original;
    uint32_t       kind = 0;
    bool           outer_open = impact.open;
    bool           outer_large = impact.large;
    bool           outer_went_off = impact.went_off;
    float          outer_at[3];
    float          at[3];
    bool           snowball;
    int32_t        result;

    memcpy(outer_at, impact.at, sizeof outer_at);
    snowball = snowballs_live() && shot != NULL &&
               memory_try_read((uintptr_t)shot + SHOT_KIND, &kind, sizeof kind) &&
               snowball_kind(kind) &&
               memory_try_read((uintptr_t)shot + SHOT_POSITION, at, sizeof at);
    impact.open     = snowball;
    impact.large    = (kind == SHOT_KIND_THERMAL);
    impact.went_off = false;
    if (snowball) {
        memcpy(impact.at, at, sizeof impact.at);
    }
    result = original(shot, code, other);
    if (snowball && impact.went_off) {
        if (kind == SHOT_KIND_THERMAL) {
            hide_shot(SHOT_KIND_FIREBALL, at);
        }
        ball_cloud_start(at, (kind == SHOT_KIND_THERMAL) ? THERMAL_SIZE : GRENADE_SIZE);
        if (!impact.reported) {
            impact.reported = true;
            log_info("the first burst: a %s at (%.2f, %.2f, %.2f), end code %d",
                     (kind == SHOT_KIND_THERMAL) ? "thermal detonator" : "grenade",
                     (double)at[0], (double)at[1], (double)at[2], (int)code);
        }
    }
    impact.open     = outer_open;
    impact.large    = outer_large;
    impact.went_off = outer_went_off;
    memcpy(impact.at, outer_at, sizeof impact.at);
    return result;
}

/* The energy ball's own sound and its lightning, each called from its blast alone. */
static int32_t __cdecl hook_gungan_sound(int32_t cue, const char *name, int32_t *handle,
                                         const float *at, uint32_t flags)
{
    if (impact.gungan_blast) {
        return ball_voice_play(cue, name, handle, at, flags, BALL_VOICE_BURST_LARGE);
    }
    return ((play_by_name_fn_t)impact.sites.play_by_name)(cue, name, handle, at, flags);
}

static int32_t __cdecl hook_arc(void *on, void *from, float seconds, float width,
                                uint32_t colour, int32_t hurts)
{
    if (impact.gungan_blast) {
        return 0;
    }
    return ((arc_fn_t)impact.sites.arc)(on, from, seconds, width, colour, hurts);
}

/* The ball stays in the world for half a second after it has gone off, fading, and leaves a sphere
 * that grows. Both are hidden and the snow starts where they are; the hurt is the original's. */
static void __cdecl hook_gungan_blast(void *shot)
{
    gungan_blast_fn_t original = (gungan_blast_fn_t)impact.gungan.original;
    bool              outer = impact.gungan_blast;
    uint32_t          flags = 0;
    uint32_t          body = 0;
    float             at[3];
    bool              snowball;

    snowball = snowballs_live() && shot != NULL &&
               memory_try_read((uintptr_t)shot + SHOT_FLAGS, &flags, sizeof flags) &&
               (flags & SHOT_FLAG_GONE_OFF) == 0u &&
               memory_try_read((uintptr_t)shot + SHOT_POSITION, at, sizeof at) &&
               memory_try_read((uintptr_t)shot + SHOT_BODY, &body, sizeof body);
    impact.gungan_blast = snowball;
    original(shot);
    impact.gungan_blast = outer;
    if (snowball) {
        hide_shot(SHOT_KIND_SPHERE, at);
        hide_body(body);
        ball_cloud_start(at, GUNGAN_SIZE);
    }
}

static bool place(detour_t *detour, uintptr_t target, const void *hook, size_t prologue,
                  const char *name)
{
    if (!detour_install(detour, target, hook, prologue)) {
        log_error("the detour on %s at %08X could not be placed, so a snowball goes off as a "
                  "grenade does", name, (unsigned)target);
        return false;
    }
    log_info("%s at %08X goes through snowballs (%s)", name, (unsigned)target,
             detour->chained ? "in front of a hook already there" : "the first hook on it");
    return true;
}

/* A call that stays the game's is no reason to give up the snow. */
static bool redirect(uintptr_t call, const void *hook, const char *what)
{
    patch_result_t result = patch_redirect_call(call, hook);

    if (result != PATCH_RESULT_OK) {
        log_warning("the call at %08X could not be redirected (%s), so %s stays the game's",
                    (unsigned)call, patch_result_text(result), what);
    }
    return result == PATCH_RESULT_OK;
}

bool ball_impact_install(const ball_sites_t *sites)
{
    impact.sites = *sites;
    ball_voice_install(sites);
    (void)redirect(sites->sound_call, (const void *)hook_sound, "the sound of a grenade going off");
    (void)redirect(sites->bounce_call, (const void *)hook_bounce, "the clank of a detonator");
    (void)redirect(sites->gungan_sound, (const void *)hook_gungan_sound,
                   "the sound of an energy ball");
    (void)redirect(sites->arc_call[0], (const void *)hook_arc, "the first arc of an energy ball");
    (void)redirect(sites->arc_call[1], (const void *)hook_arc, "the second arc of an energy ball");
    impact.installed =
        place(&impact.emitter, sites->emitter_spawn, (const void *)hook_emitter_spawn,
              EMITTER_SPAWN_PROLOGUE, "emitter_spawnBuiltin") &&
        place(&impact.scorch, sites->scorch, (const void *)hook_scorch, SCORCH_PROLOGUE,
              "fx_scorch") &&
        place(&impact.streak, sites->streak, (const void *)hook_streak, STREAK_PROLOGUE,
              "shot_streak") &&
        place(&impact.ends, sites->shot_ends, (const void *)hook_shot_ends,
              SHOT_ENDS_PROLOGUE, "shot_ends") &&
        place(&impact.gungan, sites->gungan_blast, (const void *)hook_gungan_blast,
              GUNGAN_BLAST_PROLOGUE, "shot_energyBallDetonate");
    return impact.installed;
}

bool ball_impact_installed(void)
{
    return impact.installed;
}

void ball_impact_reset_report(void)
{
    impact.reported = false;
}
