/* ball_sites.h: the engine's shots, and the routines their explosions are made with.
 *
 * A thrown grenade is a shot: a record on the active shot list with a kind, a position and a
 * body, the object bapobj_drawAll draws. Nothing here writes. The patterns are resolved once at
 * install.
 */
#ifndef SNOWBALLS_BALL_SITES_H
#define SNOWBALLS_BALL_SITES_H

#include "common/world_draw.h"

#include <stdbool.h>
#include <stdint.h>

/* --- the shot record, 0x12C bytes ------------------------------------------------------------ */
#define SHOT_NEXT      0x00u   /* the list's link, read at 0x00452504 */
#define SHOT_POSITION  0x20u   /* float[3] */
#define SHOT_KIND      0x80u   /* the row of the shot table it was made from */
#define SHOT_FLAGS     0x84u   /* read at 0x004560D4 */
#define SHOT_BODY      0xA0u   /* its bapObj, read at 0x004535BF */

/* --- bapObj ---------------------------------------------------------------------------------- */
#define OBJ_OWNER 0xA0u        /* for a shot's body, the shot record: the contact callback's link
                                * back */

/* The kinds: 5 is pwrgrend.baf, 10 is pwrthrm1.baf and 12 is pwrgball.baf, the Gungan energy ball.
 * 30 is the fireball a detonator leaves, made in shot_ends and only for kind 10, and 37 the sphere
 * an energy ball leaves, made at 0x004560F8 and nowhere else. */
#define SHOT_KIND_GRENADE  5u
#define SHOT_KIND_THERMAL  10u
#define SHOT_KIND_GUNGAN   12u
#define SHOT_KIND_FIREBALL 30u
#define SHOT_KIND_SPHERE   37u

/* A shot of one of the three kinds that are snowballs. */
static inline bool snowball_kind(uint32_t kind)
{
    return kind == SHOT_KIND_GRENADE || kind == SHOT_KIND_THERMAL || kind == SHOT_KIND_GUNGAN;
}

/* shot_ends(shot, code, other): a shot's end. Its answer is handed on as it is. */
typedef int32_t (__cdecl *shot_ends_fn_t)(void *shot, int32_t code, void *other);

/* emitter_spawnBuiltin(name, x, y, z, template): starts one of the engine's particle effects and
 * answers its slot, -1 when there is none. emitter_setDir (0x004207F7), the one thing the
 * explosions do with the slot, refuses a negative one. */
typedef int32_t (__cdecl *emitter_spawn_fn_t)(const char *name, float x, float y, float z,
                                              int32_t template_id);

/* fx_scorch(at, direction, size, type): burns a mark into the polygons around a point. */
typedef void (__cdecl *scorch_fn_t)(const float *at, const float *direction, float size,
                                    int32_t type);

/* shot_streak(mode, at): a short light at a point. Modes 1 and 3 are the orange of a hit, 5 the
 * white of the energy ball. */
typedef void (__cdecl *streak_fn_t)(int32_t mode, const float *at);
#define STREAK_WORLD_HIT 1
#define STREAK_END       3
#define STREAK_WHITE     5

/* bapsound_playByName(cue, name, handle, at, flags): plays a wave by its file name and answers
 * its channel, -1 when it did not. */
typedef int32_t (__cdecl *play_by_name_fn_t)(int32_t cue, const char *name, int32_t *handle,
                                             const float *at, uint32_t flags);

/* shot_energyBallDetonate(shot): the energy ball's whole blast. It makes the sphere, hurts everyone
 * within 4 units, hangs two arcs of lightning on each and plays its own sound. The flag marks a
 * ball that has gone off already, for which it does nothing. */
typedef void (__cdecl *gungan_blast_fn_t)(void *shot);
#define SHOT_FLAG_GONE_OFF    0x00020000u
#define GUNGAN_BLAST_PROLOGUE 6u

/* fxzappo_create(on, from, seconds, width, colour, hurts): one arc of lightning, a picture only
 * when `hurts` is 0, as both of the ball's are. Answers the arc, or 0. */
typedef int32_t (__cdecl *arc_fn_t)(void *on, void *from, float seconds, float width,
                                    uint32_t colour, int32_t hurts);

/* texture_drawSprite(texture, left, right, top, bottom, colour, fill) and the polygon draw it
 * ends in, drawNGon(vertices, count, clip flags). */
typedef void (__cdecl *sprite_fn_t)(void *texture, float left, float right, float top,
                                    float bottom, uint32_t argb, float fill);
typedef void (__cdecl *quad_fn_t)(world_tl_vertex_t *vertices, int32_t count, uint32_t flags);
#define STATUS_WEAPON 0x08u    /* the weapon in the hand, read at 0x00459803 */

/* What a detour on each takes: whole instructions without a relative operand. */
#define SHOT_ENDS_PROLOGUE     6u
#define EMITTER_SPAWN_PROLOGUE 6u
#define SCORCH_PROLOGUE        6u
#define STREAK_PROLOGUE        11u

typedef struct ball_sites {
    uintptr_t                shot_ends;      /* 0x004535AF */
    uintptr_t                emitter_spawn;  /* 0x0042457D */
    uintptr_t                scorch;         /* 0x00456E8B */
    uintptr_t                streak;         /* 0x00453256 */
    const volatile uint32_t *active_shots;   /* the list's head, 0x00872FB8 */
    uintptr_t                sound_call;     /* 0x00453CB0, shot_impact's one sound */
    uintptr_t                bounce_call;    /* 0x00455E83, the detonator's clank */
    uintptr_t                gungan_blast;   /* 0x004560CB */
    uintptr_t                gungan_sound;   /* 0x00456348, the one sound it plays */
    uintptr_t                arc_call[2];    /* 0x0045621F and 0x00456246, its lightning */
    uintptr_t                arc;            /* 0x0043CD39, where those two go */
    uintptr_t                play_by_name;   /* 0x004171A1, where that call goes */
    uintptr_t                icon_call;      /* 0x0045980E, the status bar's weapon picture */
    uintptr_t                sprite;         /* 0x0042963B, where that call goes */
    uintptr_t                quad_call;      /* 0x00429853, the last call of that routine */
    uintptr_t                quad;           /* 0x00487260, where that call goes */
    const volatile uint32_t *status;         /* the status record's pointer, 0x0086D57C */
} ball_sites_t;

/* Resolves the table and fills `out`. False, with the reason logged, when any location did not
 * resolve; nothing may then be installed. */
bool ball_sites_resolve(ball_sites_t *out);

#endif /* SNOWBALLS_BALL_SITES_H */
