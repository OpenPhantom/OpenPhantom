/* original_hold.c: the game's own movement while a key or a button is held, without the game.
 *
 * Three parts. The rule: which control of the game's the setting names, and when the game must not
 * see it. The steering of one substep, run through the real phase with the hold down and up. And
 * the camera follow, which has to take over from where the camera stands and not from where it was.
 */
#include "unittest.h"

#include "camera_follow.h"
#include "enhanced_input_internal.h"
#include "free_look.h"
#include "input_config.h"
#include "input_gate.h"
#include "mouse_look.h"
#include "original_hold.h"
#include "original_hold_rule.h"
#include "pad_run.h"
#include "pad_stick.h"
#include "player_record.h"
#include "steer_lean.h"
#include "steer_log.h"
#include "strafe_walk.h"
#include "view_lead.h"

#include "common/pad_buttons.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

#define SUBSTEP   (1.0f / 32.0f)
#define TURN_RATE 120.0f
#define ONE_TURN  (TURN_RATE * SUBSTEP)
#define FORWARD_BIT 1u
#define BACK_BIT    2u

/* --- what the phase asks for, answered here -------------------------------------------------- */

enhanced_input_state_t input_state;

static struct {
    input_config_t config;
    bool     held;
    bool     free_look;
    int      mode;
    float    mouse_step;
    float    keys;           /* the game's turn axis, positive LEFT */
    float    pad_x;          /* positive RIGHT */
    float    pad_y;
    bool     pad;
    int      free_look_steps;
    uint32_t record[PLAYER_RECORD_SIZE / 4 + 1];
} world;

static uint8_t *record(void)
{
    return (uint8_t *)world.record;
}

static uint32_t move_bits(void)
{
    return world.record[PLAYER_MOVE_INPUT / 4];
}

bool original_hold_is_down(void) { return world.held; }
bool free_look_is_enabled(void) { return world.free_look; }
bool free_look_level_owns_camera(void) { return false; }
bool free_look_aim_stance(void) { return false; }
const input_config_t *input_config(void) { return &world.config; }
uint8_t *player_sites_record(const player_sites_t *sites) { (void)sites; return record(); }
void input_gate_note_phase_ran(void) { }
bool input_gate_session_holds(void) { return false; }
bool pad_run_held(void) { return false; }
void steer_lean_release(void) { }
bool view_lead_is_active(void) { return false; }
float view_lead_take_substep(float taken) { (void)taken; return 0.0f; }

int player_sites_mode_index(const player_sites_t *sites, const uint8_t *at)
{
    (void)sites;
    (void)at;
    return world.mode;
}

float mouse_look_take_substep_degrees(float seconds)
{
    (void)seconds;
    return world.mouse_step;
}

bool steer_lean_apply(const uint8_t *at, float engine_rate, float hand_rate, bool keys, float dt)
{
    (void)at;
    (void)engine_rate;
    (void)hand_rate;
    (void)keys;
    (void)dt;
    return false;
}

void steer_log_substep(const uint8_t *at, steer_branch_t branch, float dt, float yaw, float travel,
                       int mode, unsigned flags)
{
    (void)at;
    (void)branch;
    (void)dt;
    (void)yaw;
    (void)travel;
    (void)mode;
    (void)flags;
}

/* As the real one answers: it takes the substep only while free look is on and nothing holds it. */
bool free_look_steer(uint8_t *at, float mouse, float strafe, float forward, bool stand, bool air,
                     bool melee)
{
    (void)at;
    (void)mouse;
    (void)strafe;
    (void)forward;
    (void)stand;
    (void)air;
    (void)melee;
    if (!world.free_look || world.held) {
        return false;
    }
    ++world.free_look_steps;
    return true;
}

bool pad_stick_is_active(void) { return world.pad; }
float pad_stick_x(void) { return world.pad ? world.pad_x : 0.0f; }
float pad_stick_y(void) { return world.pad ? world.pad_y : 0.0f; }

bool pad_stick_take_substep(uint8_t *at, bool stand, bool invert, bool sideways, float *out_strafe,
                            float *out_forward)
{
    (void)invert;
    if (!world.pad || !stand) {
        return false;
    }
    strafe_walk_apply_stick_move(at, world.pad_y, sideways ? world.pad_x : 0.0f);
    *out_strafe  = world.pad_x;
    *out_forward = world.pad_y;
    return true;
}

bool pad_stick_take_handback(uint8_t *at, bool stand, float *out_turn, float *out_forward)
{
    if (!world.pad || !stand) {
        return false;
    }
    strafe_walk_apply_stick_move(at, world.pad_y, 0.0f);
    *out_forward = world.pad_y;
    *out_turn    = world.pad_x;
    return true;
}

float enhanced_input_clamp(float value, float minimum, float maximum)
{
    return value < minimum ? minimum : (value > maximum ? maximum : value);
}

float enhanced_input_read_field(const uint8_t *at, int offset)
{
    return *(const float *)(at + offset);
}

void enhanced_input_write_field(uint8_t *at, int offset, float value)
{
    *(float *)(at + offset) = value;
}

static float __cdecl read_axis(int axis)
{
    return axis == 0 ? world.keys : 0.0f;
}

static void __cdecl engine_steer(void)
{
}

static void one_substep(void)
{
    enhanced_input_steer_thunk();
}

static void start_over(bool free_look)
{
    memset(&world, 0, sizeof world);
    world.config.mouse_look        = true;
    world.config.strafe            = true;
    world.config.restore_turn_rate = true;
    world.config.key_turn_rate     = TURN_RATE;
    world.free_look                = free_look;
    world.mode                     = PLAYER_MODE_STAND;
    enhanced_input_write_field(record(), PLAYER_FRAME_DELTA, SUBSTEP);
    memset(&input_state, 0, sizeof input_state);
    input_state.original_steer           = engine_steer;
    input_state.sites.read_absolute_axis = read_axis;
    strafe_walk_reset();
}

static bool near_to(float value, float wanted)
{
    return fabsf(value - wanted) < 0.001f;
}

/* --- the rule ------------------------------------------------------------------------------- */

static void test_the_rule(void)
{
    original_hold_rule_t rule;

    ut_section("which control the settings name");
    original_hold_rule_set(&rule, 'C', PAD_BUTTON_LEFT_SHOULDER);
    ut_check(rule.key_control == 0x2E && rule.button_control == 0x104,
             "C is the game's key 0x2E and the left bumper its button 0x104");
    ut_check(original_hold_rule_keeps(&rule, true, true, 0x2Eu) &&
                 original_hold_rule_keeps(&rule, true, true, 0x104u),
             "both are kept from the game while the scheme is on");
    ut_check(!original_hold_rule_keeps(&rule, true, true, 0x105u) &&
                 !original_hold_rule_keeps(&rule, true, true, 0x2Fu),
             "and their neighbours are not");
    ut_check(!original_hold_rule_keeps(&rule, false, true, 0x2Eu) &&
                 !original_hold_rule_keeps(&rule, false, true, 0x104u),
             "with the scheme off, or in a menu, the game has both");
    ut_check(!original_hold_rule_keeps(&rule, true, false, 0x104u),
             "a pad that only the game can read keeps its bumper");

    ut_section("when it is down");
    ut_check(original_hold_rule_down(&rule, true, true, 0u) &&
                 original_hold_rule_down(&rule, true, false, PAD_BUTTON_LEFT_SHOULDER) &&
                 !original_hold_rule_down(&rule, true, false, PAD_BUTTON_A),
             "the key alone or the button alone, and no other button");
    ut_check(!original_hold_rule_down(&rule, false, true, PAD_BUTTON_LEFT_SHOULDER),
             "and neither while the scheme is off");

    original_hold_rule_set(&rule, 0, PAD_BUTTON_LEFT_SHOULDER | PAD_BUTTON_RIGHT_SHOULDER);
    ut_check(original_hold_rule_down(&rule, true, false,
                                     PAD_BUTTON_LEFT_SHOULDER | PAD_BUTTON_RIGHT_SHOULDER) &&
                 !original_hold_rule_down(&rule, true, false, PAD_BUTTON_LEFT_SHOULDER),
             "two buttons need both");
    ut_check(!original_hold_rule_keeps(&rule, true, true, 0x104u) &&
                 !original_hold_rule_keeps(&rule, true, true, 0x105u),
             "and neither half is kept from the game, which still needs each alone");

    original_hold_rule_set(&rule, 0, 0u);
    ut_check(!original_hold_rule_down(&rule, true, true, 0xFFFFu) &&
                 !original_hold_rule_keeps(&rule, true, true, 0u) &&
                 !original_hold_rule_keeps(&rule, true, true, 0xFFFFFFFFu),
             "with no key and no button nothing is ever down and nothing is kept");
    original_hold_rule_set(&rule, 0x25, 0u);
    ut_check(rule.key_control == 0xCB, "an arrow key is an extended one, 0xCB for the left arrow");
    original_hold_rule_set(&rule, 0x64, 0u);
    ut_check(rule.key_control == 0x4B, "and the 4 of the numeric pad is not, though they share it");
}

/* --- the steering --------------------------------------------------------------------------- */

static void test_the_keys(bool free_look)
{
    int i;

    start_over(free_look);
    world.keys = 1.0f;
    one_substep();
    ut_check(near_to(input_state.pending_yaw_degrees, 0.0f) &&
                 (free_look || (move_bits() & FORWARD_BIT) != 0u),
             "not held, the left key does not turn the player");

    start_over(free_look);
    world.held = true;
    world.keys = 1.0f;
    one_substep();
    ut_check(near_to(input_state.pending_yaw_degrees, ONE_TURN),
             "held, it turns them left at the turn keys' rate");
    ut_check(move_bits() == 0u && near_to(input_state.pending_travel_degrees, 0.0f) &&
                 world.free_look_steps == 0,
             "on the spot: no step is taken, no sideways walk, and free look has no part in it");

    start_over(free_look);
    world.held = true;
    world.record[PLAYER_MOVE_INPUT / 4] = BACK_BIT;
    one_substep();
    ut_check(move_bits() == BACK_BIT && near_to(input_state.pending_yaw_degrees, 0.0f) &&
                 near_to(input_state.pending_travel_degrees, 0.0f),
             "back stays back, and the player does not turn round for it");

    start_over(free_look);
    world.held       = true;
    world.mouse_step = -2.5f;
    one_substep();
    ut_check(near_to(input_state.pending_yaw_degrees, -2.5f), "the mouse turns the player");

    start_over(free_look);
    world.keys = 1.0f;
    for (i = 0; i < 8; ++i) {
        one_substep();
    }
    world.held = true;
    world.record[PLAYER_MOVE_INPUT / 4] = 0u;
    one_substep();
    ut_check(near_to(input_state.pending_yaw_degrees, ONE_TURN),
             "a key that was down before the hold turns at once");
    world.held = false;
    one_substep();
    ut_check(near_to(input_state.pending_yaw_degrees, 0.0f) &&
                 (free_look ? world.free_look_steps == 9 : (move_bits() & FORWARD_BIT) != 0u),
             "and is a direction again the moment the hold is let go");
}

static void test_the_stick(bool free_look)
{
    start_over(free_look);
    world.held  = true;
    world.pad   = true;
    world.pad_x = 1.0f;
    one_substep();
    ut_check(near_to(input_state.pending_yaw_degrees, -ONE_TURN) && move_bits() == 0u,
             "the stick to the right turns right, on the spot");

    world.keys = -1.0f;
    one_substep();
    ut_check(near_to(input_state.pending_yaw_degrees, -ONE_TURN),
             "and no faster when the game reads the same stick as well");

    start_over(free_look);
    world.held  = true;
    world.pad   = true;
    world.pad_y = -1.0f;
    one_substep();
    ut_check((move_bits() & BACK_BIT) != 0u && (move_bits() & FORWARD_BIT) == 0u &&
                 near_to(input_state.pending_yaw_degrees, 0.0f),
             "the stick back walks backward");

    start_over(free_look);
    world.held  = true;
    world.pad   = true;
    world.pad_x = -1.0f;
    world.mode  = PLAYER_MODE_JUMP;
    one_substep();
    ut_check(near_to(input_state.pending_yaw_degrees, ONE_TURN),
             "in the air the stick turns the player too, as the turn keys do");
    world.mode = PLAYER_MODE_SABRE_ATTACK;
    one_substep();
    ut_check(near_to(input_state.pending_yaw_degrees, ONE_TURN), "and once, not twice, in a swing");
}

/* --- the camera follow ------------------------------------------------------------------------ */

static void test_the_follow(void)
{
    ut_section("the camera follow under the hold");
    start_over(false);
    camera_follow_configure(true, true, 0.6f, 120.0f, 0.35f, 25.0f);
    ut_check(camera_follow_wants_camera(), "with free look off the follow has the camera");
    camera_follow_step(90.0f, 0.1f);
    ut_check(camera_follow_offset_degrees() != 0.0f, "and leans it on a sidestep");

    world.held = true;
    ut_check(!camera_follow_wants_camera(), "held, it lets go");
    camera_follow_step(90.0f, 0.1f);
    world.held = false;
    camera_follow_resume(-7.5f);
    ut_check(camera_follow_wants_camera() && near_to(camera_follow_offset_degrees(), -7.5f),
             "let go, it starts from where the camera stands, so the view does not jump");
    camera_follow_resume((float)NAN);
    ut_check(near_to(camera_follow_offset_degrees(), -7.5f),
             "and an angle that is not a number is not taken");
}

int main(void)
{
    test_the_rule();
    ut_section("the keys, with strafe alone");
    test_the_keys(false);
    ut_section("the keys, with free look as well");
    test_the_keys(true);
    ut_section("the stick, with strafe alone");
    test_the_stick(false);
    ut_section("the stick, with free look as well");
    test_the_stick(true);
    test_the_follow();
    return ut_summary("the original movement while held");
}
