/* sleigh_ride.c: see sleigh_ride.h. */
#include "sleigh_ride.h"

#include "ride_sites.h"
#include "santa_sleighs.h"
#include "sleigh_air.h"
#include "sleigh_bells.h"
#include "sleigh_draw.h"
#include "sleigh_flight.h"
#include "sleigh_park.h"
#include "sleigh_pilot.h"
#include "sleigh_view.h"

#include "common/cinematic_gate.h"
#include "common/detour.h"
#include "common/floor_probe.h"
#include "common/frame_hook.h"
#include "common/ini.h"
#include "common/ini_switch.h"
#include "common/level_place.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/model_frame.h"
#include "common/model_view.h"
#include "common/session_note.h"

#include <windows.h>

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define RUN_SPEED        3.5f       /* units a second, what the engine asks for a run */
#define SPEED_STANDARD   2.0f       /* RideSpeed, times a run */
#define SPEED_LEAST      1.0f
#define SPEED_MOST       3.0f
#define SETTINGS_EVERY   1000u      /* milliseconds */

/* Getting in, the sleigh slides to the player's feet in this many milliseconds. */
#define SLIDE_TIME       300.0f

/* The floor is asked for from this far above the player's, and the engine takes one up to a unit
 * over the point it is asked about. */
#define ASK_FROM         0.4f

/* The engine moves the pose on once a step. Between two steps the picture eases after it, in this
 * many seconds. */
#define POSE_TIME        0.06f

#define RADIANS          0.017453293f
#define LEVEL_UNKNOWN    (-1)

typedef enum sleigh_state {
    STATE_NONE = 0,
    STATE_PARKED,
    STATE_DRIVEN
} sleigh_state_t;

static struct {
    ini_switch_t   on;
    ride_sites_t   sites;
    detour_t       steps;
    detour_t       drawn;
    float          speed;
    uint64_t       settings_read;

    sleigh_state_t state;
    int            level;            /* the one the sleigh is in */
    sleigh_place_t place;            /* where it is parked, or was when the player got in */
    bool           stepped_away;     /* since it was left, so a press beside it is for getting in */
    float          light[3];         /* on it there */
    uint64_t       got_in;           /* milliseconds */
    bool           parked_drawn;     /* this frame */
    uint64_t       posed;            /* milliseconds */
    float          nose;             /* as drawn, in degrees */
    float          lean;

    /* The player as last drawn. */
    bool           known;
    int            known_level;
    sleigh_place_t player;
    float          player_light[3];
} ride = { .on = { .section = SLEIGH_SECTION, .key = "Ride" },
           .speed = SPEED_STANDARD };

static bool in_a_session(void)
{
    session_note_t note = { false, false, false };

    return session_note_read(&note) && note.running;
}

static void read_settings(void)
{
    uint64_t now = GetTickCount64();
    float    speed;

    if (ride.settings_read != 0u && now - ride.settings_read < SETTINGS_EVERY) {
        return;
    }
    ride.settings_read = now;
    sleigh_pilot_settings();
    speed = ini_read_float(SLEIGH_SECTION, "RideSpeed", SPEED_STANDARD);
    ride.speed = (speed >= SPEED_LEAST) ? fminf(speed, SPEED_MOST) : SPEED_LEAST;
}

static void get_out_of_the_way(void)
{
    ride.state = STATE_NONE;
    sleigh_air_stop();
    sleigh_view_follow(false, 0.0f);
}

static bool live(void)
{
    if (ini_switch_poll(&ride.on)) {
        log_info(ride.on.on ? "Ride=1: a sleigh to fly is brought to the player"
                            : "Ride=0: no sleigh to fly, the hooks only forward to the engine");
    }
    if (ride.on.on && sleigh_draw_works() && !in_a_session()) {
        read_settings();
        return true;
    }
    get_out_of_the_way();
    ride.known = false;
    return false;
}

static int level_now(void)
{
    char name[16];
    int  level = LEVEL_UNKNOWN;

    return level_place_name(&level, name, sizeof name) ? level : LEVEL_UNKNOWN;
}

/* The engine's answer is how far the floor is over the point. A floor that moves is no place to
 * park. */
static bool floor_height(const float at[3], float *height)
{
    const float from[3] = { at[0], at[1], at[2] + ASK_FROM };
    float       offset = 0.0f;
    bool        moves = false;

    if (floor_probe_offset(from, &offset, &moves) != FLOOR_PROBE_FOUND || moves) {
        return false;
    }
    *height = from[2] + offset;
    return true;
}

static void bring_one(int level)
{
    if (!ride.known || ride.known_level != level) {
        return;                     /* the player has not been drawn in this level yet */
    }
    ride.place = sleigh_park_spot(&ride.player, floor_height);
    ride.level = level;
    ride.state = STATE_PARKED;
    ride.stepped_away = true;
    memcpy(ride.light, ride.player_light, sizeof ride.light);
    sleigh_bells_ring(ride.place.at);
    log_info("a sleigh is parked at %.1f %.1f %.1f, the player is at %.1f %.1f %.1f",
             (double)ride.place.at[0], (double)ride.place.at[1], (double)ride.place.at[2],
             (double)ride.player.at[0], (double)ride.player.at[1], (double)ride.player.at[2]);
}

static void get_in(uint32_t player, const float at[3])
{
    if (!sleigh_park_in_reach(&ride.place, at)) {
        log_info("the player is too far from the sleigh at %.1f %.1f %.1f to get in",
                 (double)ride.place.at[0], (double)ride.place.at[1], (double)ride.place.at[2]);
        return;
    }
    ride.got_in = GetTickCount64();
    ride.state = STATE_DRIVEN;
    ride.nose = 0.0f;
    ride.lean = 0.0f;
    sleigh_air_start(player);
    sleigh_bells_ring(at);
    log_info("the player is in the sleigh");
}

/* Landed, the sleigh stands where the player does, so the player is in reach of it until they walk
 * away. Every press of the button there got them in or out again, a button the game also uses
 * included, and a jump or a push on it became a ride that ended on the spot. */
static void park_it(const float at[3])
{
    ride.place = ride.player;
    memcpy(ride.place.at, at, sizeof ride.place.at);
    memcpy(ride.light, ride.player_light, sizeof ride.light);
    ride.state = STATE_PARKED;
    ride.stepped_away = false;
    sleigh_bells_ring(at);
    log_info("the player has left the sleigh");
}

static void fly(uint32_t player, player_step_fn_t engines)
{
    float nose = 0.0f;
    float lean = 0.0f;
    float at[3];

    if (sleigh_pilot_pressed() && !sleigh_air_land()) {
        log_info("there is no floor below the sleigh to get out on");
    }
    switch (sleigh_air_step(player, engines, RUN_SPEED * ride.speed)) {
    case AIR_LANDED:
        if (memory_try_read(player + PLAYER_POSITION, at, sizeof at)) {
            park_it(at);
        }
        break;
    case AIR_LOST:
        log_info("the sleigh is gone, the player was taken out of it");
        get_out_of_the_way();
        ride.known = false;
        break;
    case AIR_FLIES:
        break;
    }
    sleigh_view_follow(sleigh_air_pose(&nose, &lean), nose);
}

/* Only a player who stands or walks, with no action running, is brought a sleigh or gets in. An
 * action started on foot waits for an animation that flying would never finish. */
static bool stands(uint32_t player)
{
    uint32_t mode = 0;
    uint32_t action = 1;

    return memory_try_read(player + PLAYER_MODE, &mode, sizeof mode) &&
           mode == ride.sites.modes[RIDE_MODE_STAND] &&
           memory_try_read(player + PLAYER_ACTION, &action, sizeof action) && action == 0u;
}

/* The engine runs its steps only while the player is the one who moves, so a press in a menu, a
 * talk or a cutscene is never seen here. */
static void __cdecl hook_run_steps(void)
{
    player_step_fn_t engines = (player_step_fn_t)ride.steps.original;
    uint32_t         player = *ride.sites.player;
    int              level;
    float            at[3];

    if (!live() || player == 0u) {
        engines();
        return;
    }
    level = level_now();
    if (ride.state != STATE_NONE && ride.level != level) {
        get_out_of_the_way();
    }
    if (ride.state == STATE_DRIVEN) {
        fly(player, engines);
        return;
    }
    if (stands(player) && memory_try_read(player + PLAYER_POSITION, at, sizeof at)) {
        bool pressed = sleigh_pilot_pressed();

        if (ride.state == STATE_NONE) {
            bring_one(level);
        } else if (!ride.stepped_away) {
            ride.stepped_away = !sleigh_park_in_reach(&ride.place, at);
        } else if (pressed) {
            get_in(player, at);
        }
        if (ride.state == STATE_DRIVEN) {
            fly(player, engines);
            return;
        }
    }
    engines();
}

/* Where the player is, the way the body points, which a step to the side turns on its first node,
 * and the light on it. False when it cannot be seen. */
static bool look_at_player(uint32_t object, const float *pose)
{
    uint32_t   address = 0;
    rd_thing_t thing;
    rd_model_t model;
    float      turned[3];

    if (!memory_try_read(object + BAP_OBJ_THING, &address, sizeof address) ||
        !memory_try_read(address, &thing, sizeof thing) || thing.type != RD_THING_MODEL ||
        !(thing.alpha >= 0.5f) || !memory_try_read(thing.model, &model, sizeof model)) {
        return false;
    }
    ride.player = sleigh_park_of(pose);
    if (memory_try_read(thing.node_rotations, turned, sizeof turned) && isfinite(turned[1])) {
        ride.player.turn += turned[1] * RADIANS;
    }
    sleigh_light(&thing, &model, ride.player_light);
    ride.known = true;
    ride.known_level = level_now();
    return true;
}

/* How the sleigh and the player in it are turned in this frame. */
static void pose_now(float matrix[12])
{
    uint64_t now = GetTickCount64();
    float    part = 1.0f - expf(-(float)(now - ride.posed) * 0.001f / POSE_TIME);
    float    nose = 0.0f;
    float    lean = 0.0f;

    (void)sleigh_air_pose(&nose, &lean);
    ride.posed = now;
    ride.nose += (nose - ride.nose) * part;
    ride.lean += (lean - ride.lean) * part;
    flight_pose(ride.nose, ride.lean, matrix);
}

static void draw_driven(const float turned[12])
{
    float          share = (float)(GetTickCount64() - ride.got_in) / SLIDE_TIME;
    sleigh_place_t now = sleigh_park_between(&ride.place, &ride.player, share);
    float          upright[12];
    float          matrix[12];

    sleigh_park_matrix(&now, upright);
    model_compose(upright, turned, matrix);
    sleigh_draw(SLEIGH_OWN, matrix, ride.player_light);
}

static void draw_parked(void)
{
    float matrix[12];

    if (ride.state == STATE_PARKED && ride.level == level_now() &&
        !cinematic_gate_script_owns_camera() && !in_a_session()) {
        sleigh_park_matrix(&ride.place, matrix);
        sleigh_draw(SLEIGH_OWN, matrix, ride.light);
    }
}

static bool is_player(const void *obj)
{
    uint32_t player = *ride.sites.player;
    uint32_t object = 0;

    return player != 0u && memory_try_read(player + PLAYER_OBJECT, &object, sizeof object) &&
           object == (uint32_t)(uintptr_t)obj;
}

/* Not in a cutscene or a talk, and there again afterwards. */
static bool is_driven(void)
{
    return ride.state == STATE_DRIVEN && ride.level == level_now() &&
           !cinematic_gate_script_owns_camera() && !in_a_session();
}

/* The engine calls this for every object of the frame. The parked sleigh is drawn at the first
 * call, before anything the world is seen through. The player in the sleigh leans with it. */
static void __cdecl hook_thing_draw(void *obj, const float *pose, int32_t mode, int32_t drawn)
{
    model_thing_draw_fn_t original = (model_thing_draw_fn_t)ride.drawn.original;
    float                 turned[12];
    float                 matrix[12];
    bool                  driven;

    if (mode == 0 && !ride.parked_drawn) {
        ride.parked_drawn = true;
        draw_parked();
    }
    if (!ride.on.on || mode != 0 || pose == NULL || !is_player(obj)) {
        original(obj, pose, mode, drawn);
        return;
    }
    driven = is_driven();
    if (driven) {
        pose_now(turned);
        model_compose(pose, turned, matrix);
    }
    original(obj, driven ? matrix : pose, mode, drawn);
    if (drawn != 0 && look_at_player((uint32_t)(uintptr_t)obj, pose) && driven) {
        draw_driven(turned);
    }
}

static void on_frame(void)
{
    ride.parked_drawn = false;
}

bool sleigh_ride_install(void)
{
    if (!ride_sites_resolve(&ride.sites) || !cinematic_gate_install() ||
        !level_place_resolve()) {
        return false;
    }
    if (!frame_hook_add(on_frame)) {
        log_warning("the frame hook could not be placed, so there is no sleigh to fly");
        return false;
    }
    sleigh_bells_resolve();
    if (!sleigh_air_install(&ride.sites)) {
        return false;
    }
    if (!detour_install(&ride.drawn, model_view_thing_draw(), (const void *)hook_thing_draw,
                        MODEL_THING_DRAW_PROLOGUE) ||
        !detour_install(&ride.steps, ride.sites.run_steps, (const void *)hook_run_steps,
                        RUN_STEPS_PROLOGUE)) {
        log_error("a detour for the sleigh to fly could not be placed, so there is none");
        return false;
    }
    (void)sleigh_view_install(&ride.sites);
    return true;
}
