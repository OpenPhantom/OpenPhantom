/* ride_sites.h: the engine's routines and cells the sleigh to fly needs.
 *
 * Nothing here writes. The patterns are resolved once at install. Headings are in degrees and grow
 * anticlockwise seen from above, and up is +z.
 */
#ifndef SANTA_SLEIGHS_RIDE_SITES_H
#define SANTA_SLEIGHS_RIDE_SITES_H

#include <stdbool.h>
#include <stdint.h>

/* One step of the player. A mode of the player is a list of words, one for each of the engine's
 * steps in its own table: 0 runs the engine's step, 2 leaves it out, 1 ends the list and runs all
 * that are left, and any other word is the routine that runs in its place. */
typedef void (__cdecl *player_step_fn_t)(void);

enum {
    STEP_DEATH = 0,
    STEP_TIMERS,
    STEP_STEER,
    STEP_FLOOR_DRIFT,
    STEP_MODE,
    STEP_GROUND_ACTIONS,
    STEP_INPUT,
    STEP_MOVE,
    STEP_FLOOR,
    STEP_WALLS,
    STEP_BODIES,
    STEP_PUBLISH,
    STEP_COMMIT,
    PLAYER_STEPS
};
#define STEP_ENGINES   0u
#define STEP_ENDS      1u
#define STEP_LEFT_OUT  2u

/* Plr_RunPhases: walks that table for the player, once a step. */
#define RUN_STEPS_PROLOGUE 6u

/* player_save, with the chunk's number. */
typedef int32_t (__cdecl *player_save_fn_t)(int32_t chunk);
#define PLAYER_SAVE_PROLOGUE 9u

/* bapview_updateCam: once a frame. */
typedef uint32_t (__cdecl *camera_update_fn_t)(void);
#define CAMERA_UPDATE_PROLOGUE 9u

/* What a control's bindings add up to, -1 to 1. */
typedef float (__cdecl *read_axis_fn_t)(int32_t control);
#define AXIS_TURN     0      /* left is + */
#define AXIS_FORWARDS 1

typedef uint32_t (__cdecl *is_down_fn_t)(int32_t action, uint32_t *held);
#define ACTION_JUMP 3
#define ACTION_RUN  7

/* bapmap_probeWall: the face a ball of `radius`, `up` over the points, meets on the way, or 0. */
typedef uint32_t (__cdecl *probe_wall_fn_t)(const float *from, const float *to, float up,
                                            float radius, uint32_t groups);
#define WALL_GROUPS 3u

/* bapmap_slideAlongFace: turns the way to `to` along the face. False when there is no such way, and
 * `to` is then `from`. */
typedef int32_t (__cdecl *slide_fn_t)(const float *from, float *to, uint32_t face, float least);

/* Plr_HeadClearance: how far over the point the next face is, between 0.5 and 2.8. 0 is clear. */
typedef float (__cdecl *headroom_fn_t)(const float *at, uint32_t groups);
#define HEADROOM_GROUPS 0x80Bu   /* the ones the engine asks for, and everything no floor is */

/* The player's record. */
#define PLAYER_OBJECT       0x00Cu
#define PLAYER_MODE         0x060u     /* the mode's list, a pointer, 0x00447A00 */
#define PLAYER_ACTION       0x064u     /* the action running beside any mode, a routine, or 0 */
#define PLAYER_STEP         0x074u     /* float, seconds in this step */
#define PLAYER_MOVES        0x0A0u     /* whether desired is taken over */
#define PLAYER_DRIVE        0x0A4u     /* float */
#define PLAYER_SPEED        0x0B0u     /* float, units a second, 0x0044CE1D */
#define PLAYER_JUMP_SPEED   0x0B4u     /* float, then the knock's three */
#define PLAYER_CARRIED      0x0D0u     /* float[3], by a slope or a current */
#define PLAYER_MOVED        0x0E8u     /* float[3], this step */
#define PLAYER_FACING       0x100u     /* float[2] */
#define PLAYER_MOVE_WAY     0x10Cu     /* float[3], a direction */
#define PLAYER_POSITION     0x118u     /* float[3] */
#define PLAYER_DESIRED      0x124u     /* float[3] */
#define PLAYER_MOVE_INPUT   0x154u     /* 0x0044CD7E */
#define PLAYER_HEADING      0x2A0u     /* float, degrees */
#define PLAYER_TURN         0x2A4u     /* float, degrees a second */
#define PLAYER_HURT_TIMER   0x2A8u     /* float, a floor that hurts waits for it */
#define PLAYER_ON_MOVER     0x2E4u     /* whether the floor moves and takes the player along */
#define PLAYER_FLOOR        0x354u     /* the face under the player, a pointer */
#define FACE_FLAGS          0x028u     /* uint16 */
#define FACE_STEEP          0x0002u
#define FACE_HURTS          0x0400u
#define OBJECT_POSITION     0x018u     /* float[3] */

/* The places in the engine's table of modes. */
#define RIDE_MODE_STAND 0
#define RIDE_MODES      14

/* The level's sixteen camera settings. */
#define LEVEL_CAMERAS 0x0AB4u
#define CAMERAS       16u
typedef struct level_camera {
    uint32_t flags;             /* 0 follows the player */
    float    pitch;             /* 360 is level, 270 straight down */
    float    yaw;
    float    pitch_plain;       /* with the game's detail set low */
    float    off[3];            /* from the player, y is ahead and z is up */
    float    up_plain;          /* with the game's detail set low */
} level_camera_t;
_Static_assert(sizeof(level_camera_t) == 0x20u, "the stride of the level's cameras");

typedef struct ride_sites {
    uintptr_t                run_steps;      /* 0x00448297 */
    uintptr_t                save;           /* 0x004479D2 */
    uintptr_t                camera;         /* 0x00418544 */
    player_step_fn_t         stand_clip;     /* 0x0044CD61, the idle, the walk or the run */
    read_axis_fn_t           read_axis;      /* 0x0046507E */
    is_down_fn_t             is_down;        /* 0x004653CE */
    probe_wall_fn_t          probe_wall;     /* 0x0040C1AE */
    slide_fn_t               slide;          /* 0x0040CADB */
    headroom_fn_t            headroom;       /* 0x0040C464 */
    const volatile uint32_t *player;         /* the player's record, a pointer, 0x004B5220 */
    const volatile uint32_t *steps;          /* PLAYER_STEPS routines, 0x004B5228 */
    const volatile uint32_t *modes;          /* RIDE_MODES pointers, 0x004B54B0 */
    const volatile uint32_t *level;          /* a pointer, 0x008A0060 */
    volatile uint32_t       *camera_forced;  /* whether one is, 0x005BB4E8 */
    volatile uint32_t       *camera_chosen;  /* and which, 0x005BB4F0 */
} ride_sites_t;

/* Resolves the table and fills `out`. False, with the reason logged, when any location did not
 * resolve; nothing may then be installed. */
bool ride_sites_resolve(ride_sites_t *out);

#endif /* SANTA_SLEIGHS_RIDE_SITES_H */
