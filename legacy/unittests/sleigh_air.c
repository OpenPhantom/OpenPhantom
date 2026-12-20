/* sleigh_air.c: the player as the pilot, against the real sleigh_air.c and a small engine.
 *
 * The engine here is the walk through the player's steps as the real one does it, over a flat world
 * with one wall, one ceiling and an edge. What would be silent if it were wrong: a mode of ours
 * left in the player's record, which a saved game cannot hold, a player left in the air, and a
 * sleigh that goes through what stops the player.
 */
#include "unittest.h"

#include "sleigh_air.h"
#include "sleigh_bells.h"
#include "sleigh_pilot.h"

#include "common/floor_probe.h"

#include <math.h>
#include <stdbool.h>
#include <string.h>

#define RECORD_WORDS 0x100u
#define STEP_TIME    (1.0f / 32.0f)
#define GOING        7.0f
#define FLOOR        2.0f
#define EDGE         60.0f          /* no floor past this y */
#define WALL         30.0f          /* the player cannot pass this x */
#define CEILING      12.0f          /* over the floor, where y is under 0 */

static union {
    uint32_t word[RECORD_WORDS];
    float    real[RECORD_WORDS];
    uint8_t  byte[RECORD_WORDS * 4u];
} record;

static uint32_t      player_cell;
static uint32_t      steps[PLAYER_STEPS];
static uint32_t      modes[RIDE_MODES];
static uint32_t      stand[1] = { STEP_ENDS };
static uint32_t      dead[1] = { STEP_ENDS };
static flight_wish_t wish;
static uint32_t      mode_seen;
static uint32_t      inputs;
static bool          dies;

#define WORD(offset) record.word[(offset) / 4u]
#define REAL(offset) record.real[(offset) / 4u]

/* --- what the DLL's other files and the engine answer --------------------------------------- */

void sleigh_bells_along(const float at[3], float speed, float step)
{
    (void)at;
    (void)speed;
    (void)step;
}

void sleigh_pilot_gets_in(void)
{
}

flight_wish_t sleigh_pilot_wish(const ride_sites_t *sites)
{
    (void)sites;
    return wish;
}

/* As the engine, it takes a floor up to a unit over the point. */
floor_probe_result_t floor_probe_offset(const float *at, float *offset, bool *moves)
{
    if (at[1] > EDGE || at[2] < FLOOR - 1.0f) {
        return FLOOR_PROBE_NONE;
    }
    *offset = FLOOR - at[2];
    *moves = false;
    return FLOOR_PROBE_FOUND;
}

static float __cdecl headroom(const float *at, uint32_t groups)
{
    float room = FLOOR + CEILING - at[2];

    (void)groups;
    return (at[1] < 0.0f && room >= 0.5f && room <= 2.8f) ? room : 0.0f;
}

static uint32_t __cdecl probe_wall(const float *from, const float *to, float up, float radius,
                                   uint32_t groups)
{
    (void)up;
    (void)groups;
    return (from[0] <= WALL && to[0] > WALL - radius) ? 1u : 0u;
}

static int32_t __cdecl slide(const float *from, float *to, uint32_t face, float least)
{
    (void)face;
    (void)least;
    to[0] = from[0];
    if (to[1] == from[1]) {
        to[2] = from[2];
        return 0;
    }
    return 1;
}

static void __cdecl nothing(void)
{
}

static void __cdecl engine_death(void)
{
    if (dies) {
        WORD(PLAYER_MODE) = (uint32_t)(uintptr_t)dead;
    }
}

static void __cdecl engine_timers(void)
{
    REAL(PLAYER_STEP) = STEP_TIME;
}

static void __cdecl engine_input(void)
{
    ++inputs;
    mode_seen = WORD(PLAYER_MODE);
}

/* What the engine's own move would do with what it is left. */
static void __cdecl engine_move(void)
{
    REAL(PLAYER_HEADING) += REAL(PLAYER_TURN) * STEP_TIME;
    memcpy(&REAL(PLAYER_DESIRED), &REAL(PLAYER_POSITION), 12u);
    REAL(PLAYER_DESIRED + 4u) += REAL(PLAYER_SPEED);
}

static void __cdecl engine_commit(void)
{
    if (WORD(PLAYER_MOVES) != 0u) {
        memcpy(&REAL(PLAYER_POSITION), &REAL(PLAYER_DESIRED), 12u);
    }
}

/* The walk of 0x00448297, word for word. */
static void __cdecl run_steps(void)
{
    uint32_t entry = 0;
    uint32_t step;

    for (step = 0; step < PLAYER_STEPS; ++step) {
        const uint32_t *list = (const uint32_t *)(uintptr_t)WORD(PLAYER_MODE);

        if (list[entry] == STEP_ENGINES || list[entry] == STEP_ENDS) {
            ((player_step_fn_t)(uintptr_t)steps[step])();
        } else if (list[entry] != STEP_LEFT_OUT) {
            ((player_step_fn_t)(uintptr_t)list[entry])();
        }
        list = (const uint32_t *)(uintptr_t)WORD(PLAYER_MODE);
        if (list[entry] != STEP_ENDS) {
            ++entry;
        }
    }
}

/* --- the checks ----------------------------------------------------------------------------- */

static uint32_t me(void)
{
    return (uint32_t)(uintptr_t)&record;
}

static bool stands(void)
{
    return WORD(PLAYER_MODE) == (uint32_t)(uintptr_t)stand;
}

static void set_up(void)
{
    ride_sites_t sites;
    uint32_t     i;

    memset(&sites, 0, sizeof sites);
    for (i = 0; i < PLAYER_STEPS; ++i) {
        steps[i] = (uint32_t)(uintptr_t)nothing;
    }
    steps[STEP_DEATH]  = (uint32_t)(uintptr_t)engine_death;
    steps[STEP_TIMERS] = (uint32_t)(uintptr_t)engine_timers;
    steps[STEP_INPUT]  = (uint32_t)(uintptr_t)engine_input;
    steps[STEP_MOVE]   = (uint32_t)(uintptr_t)engine_move;
    steps[STEP_COMMIT] = (uint32_t)(uintptr_t)engine_commit;
    modes[RIDE_MODE_STAND] = (uint32_t)(uintptr_t)stand;
    player_cell = me();
    sites.stand_clip = nothing;
    sites.probe_wall = probe_wall;
    sites.slide      = slide;
    sites.headroom   = headroom;
    sites.player     = &player_cell;
    sites.steps      = steps;
    sites.modes      = modes;
    /* There is no save to put a detour on here, and the rest is set up before it is tried. */
    (void)sleigh_air_install(&sites);
}

static void get_in(float x, float y, float heading)
{
    memset(&record, 0, sizeof record);
    memset(&wish, 0, sizeof wish);
    WORD(PLAYER_MODE) = (uint32_t)(uintptr_t)stand;
    REAL(PLAYER_POSITION) = x;
    REAL(PLAYER_POSITION + 4u) = y;
    REAL(PLAYER_POSITION + 8u) = FLOOR;
    REAL(PLAYER_HEADING) = heading;
    dies = false;
    sleigh_air_start(me());
}

static air_end_t fly(float seconds)
{
    air_end_t end = AIR_FLIES;
    int       i;

    for (i = 0; i < (int)(seconds / STEP_TIME) && end == AIR_FLIES; ++i) {
        end = sleigh_air_step(me(), run_steps, GOING);
        if (end != AIR_LOST && !stands()) {
            ut_check(false, "the player's own mode is back after every step");
            return end;
        }
    }
    return end;
}

static void test_flight(void)
{
    ut_section("in the air");
    get_in(0.0f, 10.0f, 0.0f);
    REAL(PLAYER_SPEED) = 3.0f;
    REAL(PLAYER_TURN) = 90.0f;
    ut_check(fly(1.0f) == AIR_FLIES && REAL(PLAYER_POSITION + 4u) == 10.0f &&
                 REAL(PLAYER_POSITION + 8u) == FLOOR && REAL(PLAYER_HEADING) == 0.0f,
             "getting in stops the walk, and nothing moves until it is asked to");
    ut_check(inputs == 32u && mode_seen != (uint32_t)(uintptr_t)stand && stands(),
             "the weapon still works, in a mode of its own that is gone after the step");
    wish.faster = true;
    (void)fly(2.0f);
    ut_check(REAL(PLAYER_POSITION + 4u) > 18.0f && REAL(PLAYER_POSITION) == 0.0f,
             "it goes the way the player faces");
    wish.faster = false;
    wish.climb = 1.0f;
    (void)fly(2.0f);
    ut_checkf(REAL(PLAYER_POSITION + 8u) > FLOOR + 5.0f, "and climbs, to %.1f over the floor",
              (double)(REAL(PLAYER_POSITION + 8u) - FLOOR));
    wish.climb = 0.0f;
    wish.turn = 1.0f;
    (void)fly(0.5f);
    ut_check(REAL(PLAYER_HEADING) > 10.0f && REAL(PLAYER_HEADING) < 60.0f &&
                 REAL(PLAYER_FACING) < 0.0f,
             "a turn to the left grows the heading, and the player faces that way");
}

static void test_limits(void)
{
    int i;

    ut_section("what stops it");
    get_in(20.0f, 10.0f, 270.0f);
    wish.faster = true;
    (void)fly(5.0f);
    ut_check(REAL(PLAYER_POSITION) > 25.0f && REAL(PLAYER_POSITION) <= WALL,
             "a wall, head on");
    REAL(PLAYER_HEADING) = 300.0f;
    wish.climb = 1.0f;
    (void)fly(2.0f);
    ut_check(REAL(PLAYER_POSITION) <= WALL && REAL(PLAYER_POSITION + 4u) > 12.0f &&
                 REAL(PLAYER_POSITION + 8u) > FLOOR + 1.5f,
             "at an angle it goes along the wall, and it can climb there");

    get_in(0.0f, -100.0f, 0.0f);
    wish.faster = true;
    wish.climb = 1.0f;
    (void)fly(3.0f);
    ut_checkf(REAL(PLAYER_POSITION + 8u) > FLOOR + 8.0f &&
                  REAL(PLAYER_POSITION + 8u) <= FLOOR + CEILING - 1.8f &&
                  REAL(PLAYER_POSITION + 4u) > -90.0f,
              "a ceiling holds it at %.1f over the floor, and it flies on",
              (double)(REAL(PLAYER_POSITION + 8u) - FLOOR));

    get_in(0.0f, 10.0f, 0.0f);
    wish.faster = true;
    wish.climb = 1.0f;
    for (i = 0; i < 4; ++i) {
        (void)fly(5.0f);
    }
    ut_check(REAL(PLAYER_POSITION + 8u) <= FLOOR + FLIGHT_CEILING + 0.01f &&
                 REAL(PLAYER_POSITION + 4u) > EDGE &&
                 REAL(PLAYER_POSITION + 4u) <= EDGE + FLIGHT_OUT_MOST + 0.01f,
             "no higher than its ceiling, and no further than it may from the last floor");
    ut_check(!sleigh_air_land(), "with no floor below there is no getting out");
    wish.climb = 0.0f;
    sleigh_air_stop();
    ut_check(REAL(PLAYER_POSITION + 8u) == FLOOR && REAL(PLAYER_POSITION + 4u) <= EDGE,
             "taken away there, it leaves the player on the last floor");
}

static void test_end(void)
{
    ut_section("getting out");
    get_in(0.0f, 10.0f, 0.0f);
    wish.faster = true;
    wish.climb = 1.0f;
    (void)fly(2.0f);
    ut_check(sleigh_air_land() && fly(8.0f) == AIR_LANDED &&
                 fabsf(REAL(PLAYER_POSITION + 8u) - FLOOR) < 0.06f && stands(),
             "it comes down, and the player stands on the floor in the engine's own mode");

    get_in(0.0f, 10.0f, 0.0f);
    wish.faster = true;
    (void)fly(1.0f);
    dies = true;
    ut_check(fly(1.0f) == AIR_LOST && WORD(PLAYER_MODE) == (uint32_t)(uintptr_t)dead,
             "a death in the air is the engine's");

    get_in(0.0f, 10.0f, 0.0f);
    (void)fly(0.5f);
    REAL(PLAYER_POSITION) = 25.0f;
    ut_check(fly(0.1f) == AIR_LOST && REAL(PLAYER_POSITION) == 25.0f && stands(),
             "a player put somewhere else is no longer in it");
}

int main(void)
{
    set_up();
    test_flight();
    test_limits();
    test_end();
    return ut_summary("the player in the sleigh");
}
