/* sleigh_air.c: see sleigh_air.h. */
#include "sleigh_air.h"

#include "sleigh_bells.h"
#include "sleigh_flight.h"
#include "sleigh_pilot.h"

#include "common/detour.h"
#include "common/floor_probe.h"
#include "common/logging.h"
#include "common/memory.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#define RADIANS       0.017453293f

/* The ball that feels for walls: its size, and how far over the player's feet it is. */
#define FEELER        0.4f
#define FEELER_UP     0.6f

/* Kept free over the feet, for the player who stands in it. */
#define ROOM          1.9f
#define ROOM_LEAST    1.5f

/* A floor no higher than this over the feet is one to go up on. */
#define STEP_UP       0.6f
#define PLENTY        100.0f

/* Further than this in one step is no flying. */
#define JUMPED        3.0f

/* Over this the floor below has no say about the player. */
#define OFF_FLOOR     0.3f

/* A wait too short to see, which still keeps a floor from hurting in this step. */
#define NO_HURT       1.0e-6f

/* A wall met head on takes this part of the speed each step, and one it only brushes far less. */
#define WALL_TAKES    0.12f

static struct {
    ride_sites_t sites;
    detour_t     save;
    bool         flies;
    bool         landing;
    flight_t     flight;
    uint32_t     player;
    uint32_t     stand;                 /* the mode it stands in for */
    float        going_speed;
    float        at[3];                 /* after the last step */
    float        over;                  /* the floor */
    bool         over_floor;
    float        last[3];               /* the last floor below it */
    float        safe[3];               /* and the last one the player can stand on */
} air;

static void write_floats(uint32_t offset, const float *values, uint32_t count)
{
    (void)memory_try_write(air.player + offset, values, count * sizeof values[0]);
}

static bool read_floats(uint32_t offset, float *values, uint32_t count)
{
    uint32_t i;

    if (!memory_try_read(air.player + offset, values, count * sizeof values[0])) {
        return false;
    }
    for (i = 0; i < count; ++i) {
        if (!isfinite(values[i])) {
            return false;
        }
    }
    return true;
}

static void clear(uint32_t offset, uint32_t words)
{
    static const float ZERO[4] = { 0.0f };

    write_floats(offset, ZERO, words);
}

static void engines_step(int step)
{
    ((player_step_fn_t)(uintptr_t)air.sites.steps[step])();
}

static bool floor_under(const float at[3], float *height, bool *moves)
{
    float offset = 0.0f;

    if (floor_probe_offset(at, &offset, moves) != FLOOR_PROBE_FOUND) {
        return false;
    }
    *height = at[2] + offset;
    return true;
}

/* How far over the feet the next face is. The engine's routine for it leaves out the undersides
 * that are floors of their own, so those are asked for from the player's head. */
static float room_over(const float at[3])
{
    const float head[3] = { at[0], at[1], at[2] + ROOM };
    float       room = air.sites.headroom(at, HEADROOM_GROUPS);
    float       height = 0.0f;
    bool        moves = false;

    if (!(room > 0.0f)) {
        room = PLENTY;
    }
    if (floor_under(head, &height, &moves) && height - at[2] > STEP_UP) {
        room = fminf(room, height - at[2]);
    }
    return room;
}

/* --- The steps that are its own ------------------------------------------------------------- */

/* A platform far below would take the player along, and a floor that hurts does so from any
 * height. */
static void __cdecl step_timers(void)
{
    const uint32_t none = 0;
    float          wait = 0.0f;

    if (!air.over_floor || air.over > OFF_FLOOR) {
        (void)memory_try_write(air.player + PLAYER_ON_MOVER, &none, sizeof none);
        if (read_floats(PLAYER_HURT_TIMER, &wait, 1u) && wait <= 0.0f) {
            wait = NO_HURT;
            write_floats(PLAYER_HURT_TIMER, &wait, 1u);
        }
    }
    engines_step(STEP_TIMERS);
}

/* Stands in the player's action slot while the engine reads the buttons. */
static void __cdecl no_action(void)
{
}

/* The engine's own, with the action slot shown as taken. Each action the buttons start, a Force
 * push, a shot or a change of weapon, waits for an animation the flying mode never finishes, and
 * stays in the slot after the landing, where no other action can start until a new level. Each of
 * them refuses to start while the slot is taken, and the press that lands the sleigh is a Force
 * push in the PlayStation layout. */
static void __cdecl step_input(void)
{
    const uint32_t taken = (uint32_t)(uintptr_t)no_action;
    const uint32_t empty = 0;
    uint32_t       action = 1;

    if (!memory_try_read(air.player + PLAYER_ACTION, &action, sizeof action) || action != 0u ||
        !memory_try_write(air.player + PLAYER_ACTION, &taken, sizeof taken)) {
        engines_step(STEP_INPUT);
        return;
    }
    engines_step(STEP_INPUT);
    if (memory_try_read(air.player + PLAYER_ACTION, &action, sizeof action) && action == taken) {
        (void)memory_try_write(air.player + PLAYER_ACTION, &empty, sizeof empty);
    }
}

static void __cdecl step_steer(void)
{
    clear(PLAYER_MOVE_INPUT, 1u);
    clear(PLAYER_TURN, 1u);
    clear(PLAYER_DRIVE, 1u);
    clear(PLAYER_SPEED, 1u);
    clear(PLAYER_JUMP_SPEED, 4u);
    clear(PLAYER_CARRIED, 3u);
}

/* With no input and no speed the engine's routine plays the idle and makes no footstep. */
static void __cdecl step_pose(void)
{
    air.sites.stand_clip();
}

/* The engine's own step moves the player nowhere, and lets the DLLs that wait for it go on. The
 * sleigh's move comes after it. */
static void __cdecl step_move(void)
{
    const uint32_t moves = 1;
    flight_wish_t  wish;
    flight_move_t  move;
    float          at[3];
    float          moved[3];
    float          facing[2];
    float          way[3];
    float          heading = 0.0f;
    float          seconds = 0.0f;
    float          length;
    int            i;

    if (!read_floats(PLAYER_STEP, &seconds, 1u) || !read_floats(PLAYER_HEADING, &heading, 1u)) {
        return;
    }
    engines_step(STEP_MOVE);
    if (!read_floats(PLAYER_POSITION, at, 3u)) {
        return;
    }
    wish = sleigh_pilot_wish(&air.sites);
    move = air.landing ? flight_land(&air.flight, air.over_floor ? air.over : 0.0f, seconds)
                       : flight_step(&air.flight, &wish, air.going_speed,
                                     air.over_floor ? air.over : PLENTY, seconds);

    heading = fmodf(heading + move.turn + 360.0f, 360.0f);
    facing[0] = -sinf(heading * RADIANS);
    facing[1] = cosf(heading * RADIANS);
    moved[0] = facing[0] * move.ahead;
    moved[1] = facing[1] * move.ahead;
    moved[2] = move.up;
    length = sqrtf(moved[0] * moved[0] + moved[1] * moved[1] + moved[2] * moved[2]);
    for (i = 0; i < 3; ++i) {
        at[i] += moved[i];
        way[i] = (length > 0.0f) ? moved[i] / length : 0.0f;
    }
    write_floats(PLAYER_HEADING, &heading, 1u);
    write_floats(PLAYER_FACING, facing, 2u);
    write_floats(PLAYER_MOVED, moved, 3u);
    write_floats(PLAYER_MOVE_WAY, way, 3u);
    write_floats(PLAYER_DESIRED, at, 3u);
    (void)memory_try_write(air.player + PLAYER_MOVES, &moves, sizeof moves);
}

/* As the engine does it on foot: along the wall, and where that meets another one, not at all. It
 * is handed the record's own points, as no clip knows the player by them. */
static void keep_off_walls(void)
{
    const float *from = (const float *)(uintptr_t)(air.player + PLAYER_POSITION);
    float       *to = (float *)(uintptr_t)(air.player + PLAYER_DESIRED);
    const float  height = to[2];
    uint32_t     face;

    if (from[0] == to[0] && from[1] == to[1]) {
        return;
    }
    face = air.sites.probe_wall(from, to, FEELER_UP, FEELER, WALL_GROUPS);
    if (face != 0u && (air.sites.slide(from, to, face, 0.0f) == 0 ||
                       air.sites.probe_wall(from, to, FEELER_UP, FEELER, WALL_GROUPS) != 0u)) {
        to[0] = from[0];
        to[1] = from[1];
    }
    to[2] = height;                     /* the engine's routine may have put it back */
}

/* Under a ceiling it goes no higher, and into a place too low for the player not at all. */
static void keep_under_ceiling(const float from[3], float to[3])
{
    if (room_over(to) >= ROOM) {
        return;
    }
    to[2] = fminf(to[2], from[2]);
    if (room_over(to) < ROOM_LEAST) {
        to[0] = from[0];
        to[1] = from[1];
    }
}

/* By how much shorter the way along the floor got. */
static void lose_speed(const float from[3], const float to[3])
{
    float moved[2];
    float wanted;

    if (!read_floats(PLAYER_MOVED, moved, 2u)) {
        return;
    }
    wanted = hypotf(moved[0], moved[1]);
    if (wanted > 0.0f) {
        float part = fminf(hypotf(to[0] - from[0], to[1] - from[1]) / wanted, 1.0f);

        air.flight.speed *= 1.0f - WALL_TAKES * (1.0f - part);
    }
}

static bool can_stand_there(bool moves)
{
    uint32_t face = 0;
    uint16_t flags = 0;

    return !moves && memory_try_read(air.player + PLAYER_FLOOR, &face, sizeof face) &&
           face != 0u && memory_try_read(face + FACE_FLAGS, &flags, sizeof flags) &&
           (flags & (FACE_STEEP | FACE_HURTS)) == 0u;
}

static void __cdecl step_walls(void)
{
    float from[3];
    float to[3];
    float height = 0.0f;
    float seconds = 0.0f;
    bool  moves = false;

    keep_off_walls();
    if (!read_floats(PLAYER_POSITION, from, 3u) || !read_floats(PLAYER_DESIRED, to, 3u) ||
        !read_floats(PLAYER_STEP, &seconds, 1u)) {
        return;
    }
    air.over_floor = floor_under(to, &height, &moves);
    flight_hold(from, air.last, air.over_floor, height, seconds, to);
    keep_under_ceiling(from, to);
    air.over_floor = floor_under(to, &height, &moves);
    if (air.over_floor) {
        to[2] = fmaxf(to[2], height);
        air.over = to[2] - height;
        memcpy(air.last, to, sizeof air.last);
        air.last[2] = height;
        if (can_stand_there(moves)) {
            memcpy(air.safe, air.last, sizeof air.safe);
        }
    }
    lose_speed(from, to);
    write_floats(PLAYER_DESIRED, to, 3u);
}

/* --- The mode ------------------------------------------------------------------------------- */

static uint32_t flying[PLAYER_STEPS + 1u];

static void make_mode(void)
{
    flying[STEP_DEATH]          = STEP_ENGINES;
    flying[STEP_TIMERS]         = (uint32_t)(uintptr_t)step_timers;
    flying[STEP_STEER]          = (uint32_t)(uintptr_t)step_steer;
    flying[STEP_FLOOR_DRIFT]    = STEP_LEFT_OUT;
    flying[STEP_MODE]           = (uint32_t)(uintptr_t)step_pose;
    flying[STEP_GROUND_ACTIONS] = STEP_LEFT_OUT;
    flying[STEP_INPUT]          = (uint32_t)(uintptr_t)step_input;
    flying[STEP_MOVE]           = (uint32_t)(uintptr_t)step_move;
    flying[STEP_FLOOR]          = STEP_LEFT_OUT;
    flying[STEP_WALLS]          = (uint32_t)(uintptr_t)step_walls;
    flying[STEP_BODIES]         = STEP_ENGINES;
    flying[STEP_PUBLISH]        = STEP_ENGINES;
    flying[STEP_COMMIT]         = STEP_ENGINES;
    flying[PLAYER_STEPS]        = STEP_ENDS;
}

static uint32_t mode_now(void)
{
    uint32_t mode = 0;

    return memory_try_read(air.player + PLAYER_MODE, &mode, sizeof mode) ? mode : 0u;
}

static void set_mode(uint32_t mode)
{
    (void)memory_try_write(air.player + PLAYER_MODE, &mode, sizeof mode);
}

static bool is_flying_mode(uint32_t mode)
{
    return mode == (uint32_t)(uintptr_t)flying;
}

/* On foot the engine writes only the flat part of the player's step and still adds its height to
 * where the player goes next. The floor hides that while they walk, but a flight that ended going
 * down left its last drop there, and every jump after the landing sank by it each frame. */
static void walk_level(void)
{
    clear(PLAYER_MOVED + 2u * sizeof(float), 1u);
}

static float far_apart(const float a[3], const float b[3])
{
    return hypotf(hypotf(a[0] - b[0], a[1] - b[1]), a[2] - b[2]);
}

void sleigh_air_start(uint32_t player)
{
    memset(&air.flight, 0, sizeof air.flight);
    air.player = player;
    air.landing = false;
    air.over = 0.0f;
    air.over_floor = true;
    air.flies = read_floats(PLAYER_POSITION, air.at, 3u);
    memcpy(air.last, air.at, sizeof air.last);
    memcpy(air.safe, air.at, sizeof air.safe);
    sleigh_pilot_gets_in();
}

void sleigh_air_stop(void)
{
    float at[3];

    if (air.flies && air.player == *air.sites.player && read_floats(PLAYER_POSITION, at, 3u) &&
        far_apart(at, air.at) <= JUMPED) {
        write_floats(PLAYER_POSITION, air.safe, 3u);
    }
    if (air.flies && air.player == *air.sites.player) {
        walk_level();
    }
    air.flies = false;
}

bool sleigh_air_land(void)
{
    if (!air.landing && !air.over_floor) {
        return false;
    }
    air.landing = !air.landing;
    return true;
}

bool sleigh_air_pose(float *nose, float *lean)
{
    *nose = air.flight.nose;
    *lean = air.flight.lean;
    return air.flies;
}

/* A dead body is put on the floor under it by the engine, and with none it would be put nowhere. */
static air_end_t lose_player(void)
{
    if (!air.over_floor) {
        write_floats(PLAYER_POSITION, air.safe, 3u);
    }
    walk_level();
    air.flies = false;
    return AIR_LOST;
}

air_end_t sleigh_air_step(uint32_t player, player_step_fn_t engines, float going_speed)
{
    float at[3];
    float seconds = 0.0f;

    air.player = player;
    air.stand = air.sites.modes[RIDE_MODE_STAND];
    air.going_speed = going_speed;
    if (!air.flies || !read_floats(PLAYER_POSITION, at, 3u) || far_apart(at, air.at) > JUMPED) {
        if (air.flies) {
            walk_level();
        }
        air.flies = false;
        engines();
        return AIR_LOST;
    }
    if (mode_now() != air.stand) {
        (void)lose_player();
        engines();
        return AIR_LOST;
    }
    set_mode((uint32_t)(uintptr_t)flying);
    engines();
    if (!is_flying_mode(mode_now())) {
        return lose_player();
    }
    set_mode(air.stand);
    if (!read_floats(PLAYER_POSITION, air.at, 3u)) {
        return lose_player();
    }
    if (read_floats(PLAYER_STEP, &seconds, 1u)) {
        sleigh_bells_along(air.at, air.flight.speed, seconds);
    }
    if (air.landing && air.over_floor && flight_landed(&air.flight, air.over)) {
        walk_level();
        air.flies = false;
        return AIR_LANDED;
    }
    return AIR_FLIES;
}

/* A player loaded high over the floor would fall to death, and the engine saves the number of the
 * mode, which flying has none of. */
static int32_t __cdecl hook_save(int32_t chunk)
{
    player_save_fn_t original = (player_save_fn_t)air.save.original;
    uint32_t         object = 0;
    uint32_t         mode;
    float            at[3];
    float            body[3];
    int32_t          answer;

    if (!air.flies || air.player != *air.sites.player ||
        !read_floats(PLAYER_POSITION, at, 3u) || far_apart(at, air.at) > JUMPED ||
        !memory_try_read(air.player + PLAYER_OBJECT, &object, sizeof object) ||
        !memory_try_read(object + OBJECT_POSITION, body, sizeof body)) {
        return original(chunk);
    }
    mode = mode_now();
    if (is_flying_mode(mode)) {
        set_mode(air.stand);
    }
    write_floats(PLAYER_POSITION, air.safe, 3u);
    (void)memory_try_write(object + OBJECT_POSITION, air.safe, sizeof air.safe);
    answer = original(chunk);
    (void)memory_try_write(object + OBJECT_POSITION, body, sizeof body);
    write_floats(PLAYER_POSITION, at, 3u);
    set_mode(mode);
    return answer;
}

bool sleigh_air_install(const ride_sites_t *sites)
{
    air.sites = *sites;
    make_mode();
    if (!detour_install(&air.save, sites->save, (const void *)hook_save, PLAYER_SAVE_PROLOGUE)) {
        log_error("the detour on the engine's save could not be placed, so there is no sleigh to "
                  "fly");
        return false;
    }
    return true;
}
