/* enhanced_input.c: mouse look and strafing, as a pure data patch on the player phase table.
 *
 * ==============================================================================================
 * Why this is two pointers and not a single line of patched code
 *
 * Plr_RunPhases does not call the player phases through a switch. It calls them through a pointer
 * table in .data, indexed by the phase number:
 *
 *     0x4482E0   mov  ecx, [ebp-8]                     ; the phase index
 *                call dword ptr [ecx*4 + g_plrPhases]  ; INDIRECT, THROUGH .data
 *
 * 13 entries plus a terminator of 1. Entry 2 is Plr_Steer, entry 7 is Plr_Integrate, the only
 * place a frame's displacement is built. We swap exactly those two pointers for our own thunks.
 * No byte in the camera path, no byte in the integrator, no byte in the collision code.
 *
 * And it costs no hand-written mode test: five of the fourteen player modes skip these phases
 * anyway because their descriptors say so (hanging, shimmy, auto-vault, death, turret). Swimming
 * has its OWN phase-2 pointer in its descriptor, so the steering there is the engine's own.
 *
 * The two thunks do NOT cover the same modes, and that asymmetry is used deliberately below:
 * phase 7 also runs while swimming, in a launched sidestep and in a fixed jump, which is
 * exactly where a body angle written in Stand would otherwise be stranded.
 *
 * ---- why the camera does not appear here -----------------------------------------------------
 * bapview_followYaw sets cam = interpHeading + yawOffset. In the follow state the camera
 * direction IS the player direction, so turning `heading` has already turned the camera, with the
 * authored damping and all 176 authored camera regions intact.
 *
 * ---- why aiming follows by itself ------------------------------------------------------------
 * Plr_AutoAim searches with Thing_FindNearestInCone(actor, 2, player->heading, 16.0f, ...), and
 * the melee sweep moves the contact node on the body, which carries actorYaw, which follows
 * heading. Both hang off the same number the mouse now sets.
 *
 * ---- and the OTHER control mode, which inverts both of those ---------------------------------
 * The two paragraphs above describe mouse look, and mouse look is only one of the two schemes
 * this DLL can be in. With FreeLook=1 the mouse turns the CAMERA's own yaw offset instead and the
 * body is turned toward the direction the player asks to travel, measured from the camera, so
 * the camera is no longer the player direction, and aiming no longer follows by itself and is
 * carried across Plr_AutoAim deliberately. The two schemes are mutually exclusive on any one
 * SUBSTEP, free look is asked first and, when it takes the substep, nothing here writes a view
 * yaw or a travel angle. Which of them owns the substep is a LIVE setting, not a launch-time
 * choice: free_look.c installs its machinery either way and gates it on a plain bool, so the check
 * box on the controls screen switches the scheme in the same session. free_look.c holds the whole
 * of that; this file only routes the mouse step to whichever of the two owns the substep.
 *
 * ---- the strafe channel: the engine's own legs, pointed somewhere else ------------------------
 * A sideways displacement pushed into the integrator's conveyor surcharge is the obvious way to
 * strafe, and it was how this file used to do it. It is wrong, and the reason is one line in the
 * clip selector: holding only a sideways key leaves moveInput at 0 and curSpeed at 0, so
 * Plr_StandClipSelect (0x0044CD61, index 4 of the Stand descriptor) picks an IDLE clip. The player
 * slid sideways while standing still.
 *
 * So this file does not move the player at all. It tells the engine the player is WALKING, in the
 * engine's own two fields and with the engine's own arithmetic,
 *
 *     moveInput |= 1                      the forward bit the clip selector branches on
 *     moveDrive  = dtScale30 * 0.6        exactly what Plr_Steer writes for a full forward axis
 *
 * and then turns the direction that walk comes out in. Everything else follows for free: the
 * walk and run clips, the footsteps, the speed caps and their ramp, the acceleration, the turn
 * penalty and the collision, because all of it is now the engine walking rather than us shoving.
 *
 * ---- turning the walk, without turning the view ----------------------------------------------
 * Plr_Integrate builds the frame's displacement from sincos_deg(heading) INSIDE its own body, so
 * a heading that is offset only across that one call rotates the displacement alone.
 * Afterwards heading is put back to the value the engine itself would have written, recomputed
 * with the engine's own formula and its own inputs:
 *
 *     heading = wrap360(turnWheel * frameDt + heading_before_the_offset)
 *
 * The camera never sees the offset. It is fed in phase 11 (Plr_PublishGround) and phase 1, both
 * outside the window, it takes the heading as an ARGUMENT, and it never reads the player record,
 * so the two-deep heading history it keeps for its substep interpolation only ever contains
 * restored values. What deliberately stays rotated is the displacement, desiredPos and moveDir.
 *
 * Knockback and the conveyor surcharge are added AFTER the heading term, in world axes, so they
 * are untouched by the offset. That is the reason this is done with a heading offset rather than
 * by rotating the finished displacement.
 *
 * ---- and the body is turned to match ---------------------------------------------------------
 * bapobj_setNodeYaw(hActor, 0, theta) rotates the model root. It is additive on the animation
 * rather than a replacement, and it propagates down the whole node hierarchy, so the ordinary walk
 * cycle plays while pointing where the player actually travels. The engine does the same thing to
 * the same node for its hit reaction. That angle is DAMPED rather than stepped, and it is walked
 * back down whenever the walk stops being driven; both live in strafe_walk.c, with the reasons.
 *
 * ---- the mouse is collected per FRAME, not read per substep -----------------------------------
 * The engine polls the device once per rendered frame and does it after that frame's substeps
 * have already run, so most of the hand's movement was being overwritten unread. mouse_look.c
 * collects every frame's sample and hands out a share per consumed interval. This thunk asks for
 * the step and applies it; the drain is unconditional, because taking it is how the collector is
 * told somebody is consuming.
 *
 * ---- and the upper body leans into the turn again --------------------------------------------
 * Plr_Steer ends by twisting chest and head about the model's up axis, turnWheel/12 and /10, from
 * the cell this file has to clear. Overwriting the cell afterwards is too late for that twist,
 * but the twist itself is two ABSOLUTE stores through bapobj_setNodeYaw, so steer_lean.c simply
 * re-issues them after the original with the turn the player actually made, through the engine's
 * own divisors and its own 120 deg/s clamp in either direction. That clamp is on the CELL and not
 * on the increment: the keyboard ramp's ceiling of 40 deg/s bounds only what is added, the cell
 * accumulates it, and a held key therefore climbs 12, 26, 42, 60, 80, 102 and saturates at 120 in
 * seven substeps. An earlier comment read the ramp ceiling as the cell's own and sized this whole
 * feature at a third of the truth. Nothing about movement, speed, the turn penalty or collision is
 * touched. The chest is skipped while the auto-aim claims it, because the weapon and the blade hang
 * off that node; the head has no other writer in the image.
 *
 * Where the seams went. This file installs the whole DLL: two phase thunks, the menu, the sites
 * they all depend on, and the order in which they have to come up. The thunks themselves are
 * short, and their correctness rests entirely on facts about the engine that no reader can see
 * from them, which fields the clip selector branches on, where sincos_deg is taken, which modes
 * run which phase. That evidence is most of the length.
 * Two seams have been taken. The CONFIGURATION half, its defaults, its clamps and the retired
 * keys, went into input_config.c, which touches the engine at no point. The LIVE SWITCH half went
 * into input_switches.c: the setters and availability queries the controls screen calls, and the
 * once-a-second re-read that drives the same setters from the file. None of that patches a byte,
 * reads a player record or runs on a substep, and it asks this file for the three answers it needs
 * rather than keeping a second copy of the state. The thunks were measured as a seam and rejected:
 * they read eleven fields of input_state between them.
 */
#include "enhanced_input.h"

#include "enhanced_input_internal.h"

#include "camera_follow.h"
#include "pad_axis_mute.h"
#include "pad_run.h"
#include "pad_stick.h"

#include "free_look.h"
#include "input_config.h"
#include "input_menu.h"
#include "input_mode.h"
#include "input_gate.h"
#include "input_switches.h"
#include "mouse_look.h"
#include "steer_lean.h"
#include "steer_log.h"
#include "player_record.h"
#include "player_sites.h"
#include "strafe_walk.h"
#include "view_lead.h"

#include "common/host_image.h"
#include "common/logging.h"
#include "common/patch.h"

#include <windows.h>

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MILLISECONDS_PER_SECOND 1000.0f

enhanced_input_state_t input_state;

float enhanced_input_clamp(float value, float minimum, float maximum)
{
    if (!(value >= minimum)) {          /* also catches NaN */
        return minimum;
    }
    if (value > maximum) {
        return maximum;
    }
    return value;
}

float enhanced_input_read_field(const uint8_t *record, int offset)
{
    return *(const float *)(record + offset);
}

void enhanced_input_write_field(uint8_t *record, int offset, float value)
{
    *(float *)(record + offset) = value;
}

/* ==============================================================================================
 * PHASE 7, integrating
 *
 * The view turn happens BEFORE the original, because the original consumes it: it wraps heading to
 * 0..360 right afterwards itself (0x44A6C5, call wrap360). So we do not wrap and do not clean up.
 *
 * The travel turn WRAPS the original. That is the whole trick of this feature. The integrator
 * takes sincos_deg(heading) inside its own body, so a heading that is offset across exactly that
 * one call sends the displacement somewhere else while leaving every other consumer of heading,
 * the camera above all, looking at the value it always had.
 *
 * This phase also brings the body angle home, a second reason it is thunked. Phase 2
 * does not run in every mode phase 7 runs in: swimming (whose descriptor replaces phase 2 with a
 * steer of its own), a launched sidestep and a fixed jump are the three. The model root is a
 * latch, so an angle written in Stand would otherwise stay on the model for as long as whatever
 * came next lasted. The release only ever touches the node while a non-zero angle of OURS is still
 * on it, so it unwinds our own latch only; in swimming, where this DLL never writes an angle in
 * the first place, it does nothing at all. That is the deliberate answer to a genuinely
 * new reach: the phase-7 thunk can see modes the phase-2 thunk never did.
 * ============================================================================================ */

static void __cdecl integrate_thunk(void)
{
    uint8_t *record = player_sites_record(&input_state.sites);
    float    travel = 0.0f;
    float    heading_before = 0.0f;
    float    frame_delta = 0.0f;
    bool     turning_travel = false;

    /* The same stamp as the steer thunk. Two phases rather than one, because a mode that runs
     * only one of them is still the engine reading input. */
    input_gate_note_phase_ran();

    if (!input_state.logged_integrate) {
        input_state.logged_integrate = true;
        log_info("phase 7 ran for the first time (player record %08X)",
                 (unsigned)(uintptr_t)record);
    }

    if (record != NULL) {
        frame_delta = enhanced_input_read_field(record, PLAYER_FRAME_DELTA);
    }

    /* Free look's body turn goes FIRST, and the position of this line was the entire defect that
     * shipped. Unlike the sideways walk's travel offset a few lines below, this write is NOT undone
     * afterwards: the body has really turned, and the camera anchor, the vault probe and the
     * model's own world yaw all have to see it. The travel offset, on the other hand, remembers the
     * heading so as to put it back once the original has run, and the restore recomputes
     * turnWheel * dt + heading_before. On the free-look branch phase 2 has zeroed the turn cell, so
     * that restore is exactly heading_before: capturing it BEFORE this call, as it used to, deleted
     * free look's body turn in full on every substep, while the aim stance went on recomputing the
     * same step and losing it. That is a feature that runs and does nothing. Capturing it after the
     * call makes the restore undo the offset alone.
     *
     * It still has to precede the original, for the reason it always did: the integrator takes the
     * sine and cosine of the heading inside its own body, so a heading written afterwards would not
     * reach this substep's displacement. */
    free_look_integrate(record, frame_delta);

    if (record != NULL && input_state.pending_valid) {
        /* The view step, minus what the original is about to add by itself.
         *
         * Phase 2 now leaves a real turn rate in the cell instead of a zero, so the original's own
         * `heading += turnWheel * frameDt` is no longer a no-op and would turn the view a second
         * time. Both fields are read LIVE, here, rather than remembered from phase 2:
         * Plr_UpdateFall and Plr_EnterSidle can zero the cell in between, and a remembered value
         * would then steer the view BACKWARDS by a term the engine never applied.
         *
         * Gated on having written the cell ourselves. The free-look branch and MouseLook=0 both
         * leave a zero there deliberately, and correcting for a term that is not coming would be
         * the same bug with the sign flipped. */
        float applied = input_state.pending_yaw_degrees;

        if (input_state.turn_wheel_is_ours) {
            applied -= enhanced_input_read_field(record, PLAYER_TURN_WHEEL) *
                       enhanced_input_read_field(record, PLAYER_FRAME_DELTA);
        }
        /* Finite before non-zero, and that order is the point. A comparison against zero is TRUE
         * for a value that is not a number, so the obvious guard passes exactly the value that must
         * never reach the heading: once the heading is not a number, every consumer of it is, the
         * facing vector the collision probe reads included, and nothing downstream can recover. */
        if (isfinite(applied) && applied != 0.0f) {
            float heading = enhanced_input_read_field(record, PLAYER_HEADING);

            if (isfinite(heading)) {
                enhanced_input_write_field(record, PLAYER_HEADING, heading + applied);
            }
        }

        travel = input_state.pending_travel_degrees;

        /* One damper step for the camera follow. This writes nothing into the engine; it only
         * updates the angle that free_look_camera.c reads when it is the one driving the
         * hold, so it cannot disturb the walk, the clips or the collision the fold below
         * exists for. */
        camera_follow_step(travel, frame_delta);
        if (isfinite(travel) && travel != 0.0f && frame_delta > 0.0f && frame_delta < 0.5f) {
            heading_before = enhanced_input_read_field(record, PLAYER_HEADING);
            if (isfinite(heading_before)) {
                turning_travel = true;
                enhanced_input_write_field(record, PLAYER_HEADING, heading_before + travel);
            }
        }

        if (!input_state.logged_first_input &&
            (input_state.pending_yaw_degrees != 0.0f || travel != 0.0f)) {
            input_state.logged_first_input = true;
            log_info("first input processed, view %+.2f deg, travel %+.1f deg off the body, "
                     "curSpeed %.2f, dt %.4f",
                     (double)input_state.pending_yaw_degrees, (double)travel,
                     (double)enhanced_input_read_field(record, PLAYER_CURRENT_SPEED),
                     (double)frame_delta);
        }
    }

    /* A substep phase 2 did not run, a launched sidestep or a scripted jump, has no travel for the
     * camera follow, and the follow used to take no step at all then: the offset it had reached
     * held for the whole launch while the camera hold went on applying it. Letting go of the stick
     * is a zero travel and a drift home; a mode that reads no stick is the same thing. */
    if (record != NULL && !input_state.pending_valid) {
        camera_follow_step(0.0f, frame_delta);
    }

    /* Cleared before the original rather than after it, so that a mode which runs phase 7 without
     * phase 2, a launched sidestep, a scripted jump, can never consume a value phase 2 left
     * behind in an earlier substep. */
    input_state.pending_valid = false;
    input_state.turn_wheel_is_ours = false;

    /* Exactly one damper step per substep: phase 2 takes it when it ran, this phase when it did
     * not. Read and cleared here so a substep that phase 2 skipped is never skipped twice. */
    if (!input_state.steer_ran_this_substep) {
        strafe_walk_release(record, frame_delta);
    }
    input_state.steer_ran_this_substep = false;

    input_state.original_integrate();

    if (turning_travel) {
        strafe_walk_restore_heading(record, heading_before);
    }
}

/* ============================================================================================ */
static bool swap_phase_pointers(void)
{
    input_state.original_steer     = (phase_fn_t)input_state.sites.phase_table[PHASE_STEER];
    input_state.original_integrate = (phase_fn_t)input_state.sites.phase_table[PHASE_INTEGRATE];

    if (patch_write_pointer32((uintptr_t)&input_state.sites.phase_table[PHASE_STEER],
                              (const void *)enhanced_input_steer_thunk) != PATCH_RESULT_OK) {
        log_error("phase entry %d is not writable, nothing changed", PHASE_STEER);
        return false;
    }
    if (patch_write_pointer32((uintptr_t)&input_state.sites.phase_table[PHASE_INTEGRATE],
                              (const void *)integrate_thunk) != PATCH_RESULT_OK) {
        patch_write_pointer32((uintptr_t)&input_state.sites.phase_table[PHASE_STEER],
                              (const void *)input_state.original_steer);
        log_error("phase entry %d is not writable, entry %d was rolled back",
                  PHASE_INTEGRATE, PHASE_STEER);
        return false;
    }

    return true;
}

/* Experimental fixed pitch offset for the camera matrix. */
typedef void (__cdecl *pitch_matrix_fn)(void *matrix, const float *angles);

static pitch_matrix_fn original_pitch_matrix;

static void __cdecl hook_pitch_matrix(void *matrix, const float *angles)
{
    float adjusted[3] = {
        angles[0] + input_config()->camera_pitch_offset, /* Test offset in degrees. */
        angles[1],
        angles[2]
    };

    original_pitch_matrix(matrix, adjusted);
}

static void install_pitch_test(void)
{
    static const uint8_t expected_call[] = {
        0xE8, 0xC1, 0x4D, 0x06, 0x00
    };
    const uintptr_t call_site = 0x4181F6u;
    uintptr_t target = 0;
    patch_result_t result;

    /* Refuse if this isn't the exact call in the executable we inspected. */
    if (!patch_validate_bytes(call_site, expected_call, sizeof expected_call) ||
        !patch_read_call_target(call_site, &target) ||
        target != 0x47CFBCu) {
        log_warning("pitch test: expected camera call not found; offset disabled");
        return;
    }

    original_pitch_matrix = (pitch_matrix_fn)target;
    result = patch_redirect_call(call_site, (const void *)&hook_pitch_matrix);

    if (result != PATCH_RESULT_OK) {
        original_pitch_matrix = NULL;
        log_warning("pitch test: redirect failed: %s", patch_result_text(result));
        return;
    }

    log_info("pitch test: camera matrix offset enabled: +10 degrees");
}

typedef void (__cdecl *camera_transform_fn)(const float *transform);

static camera_transform_fn original_camera_transform;

static void __cdecl hook_camera_height(const float *transform)
{
    float adjusted[12];

    for (int i = 0; i < 12; ++i)
        adjusted[i] = transform[i];

    adjusted[11] += input_config()->camera_height_offset; /* Test: lower world-space Z. */
    original_camera_transform(adjusted);
}

static void install_height_test(void)
{
    static const uint8_t expected_call[] = {
        0xE8, 0xCE, 0xDF, 0x05, 0x00
    };
    const uintptr_t call_site = 0x41833Du;
    uintptr_t target = 0;

    if (!patch_validate_bytes(call_site, expected_call, sizeof expected_call) ||
        !patch_read_call_target(call_site, &target) ||
        target != 0x476310u) {
        log_warning("height test: expected camera call not found; disabled");
        return;
    }

    original_camera_transform = (camera_transform_fn)target;

    if (patch_redirect_call(call_site, (const void *)&hook_camera_height)
        != PATCH_RESULT_OK) {
        original_camera_transform = NULL;
        log_warning("height test: redirect failed");
        return;
    }

    log_info("height test: camera Z offset enabled: -1 unit");
}


/* Everything that stands on the phase table: mouse look, free look, the pad, the camera follow,
 * the controls screen and the switch poll. AFTER the phase table, never before: several of them
 * ask whether this DLL is really driving anything, and until the two pointers are in place the
 * honest answer is no. */
static void install_features(void)
{
    install_pitch_test();
    install_height_test();
    
    mouse_look_install(input_state.sites.read_relative_axis);

    /* And free look after mouse look, which is an ordering constraint that lives in no type
     * system. Free look drains the per-frame mouse bank a second time, once per rendered frame, so
     * that the camera advances on every frame rather than only on the frames that run a substep,
     * and that is only safe while the bank is live, because the degraded path answers a live,
     * unzeroed sample that two readers would both receive. Whether the bank is live is not decided
     * until mouse_look_install has returned. Called the other way round the feature still installs
     * and still works one substep at a time, and says so, so a future reordering degrades rather
     * than doubling the turn. */
    (void)free_look_install(&input_state.sites, input_config()->strafe);

    /* After free_look_install, because that call resolves the camera sites this borrows, and it
     * installs whatever the free look setting says. */
    pad_stick_configure(input_config()->pad_stick, input_config()->pad_controller_index,
                        input_config()->pad_deadzone, input_config()->pad_run_threshold,
                        input_config()->pad_run_hysteresis);
    if (input_config()->pad_stick) {
        pad_run_install();
        input_mode_resolve();   /* only this stick goes around the engine's own bindings */
    }

    /* Not gated on the pad stick above. The axis walks the player through the engine's own
     * reading, so it does it whether or not this DLL is driving the left stick, and a player
     * running the engine's pad path with controller_input for the look meets it just the
     * same. */
    if (!input_config()->pad_engine_right_stick) {
        (void)pad_axis_mute_install(PAD_AXIS_RIGHT_STICK_VERTICAL);
    }

    camera_follow_configure(input_config()->camera_follow, input_config()->strafe,
                            input_config()->camera_follow_settle_seconds,
                            input_config()->camera_follow_rate,
                            input_config()->camera_follow_strength,
                            input_config()->camera_follow_max_degrees);

    /* The delivery filter is a DEPENDENCY of the per-frame view path, not a taste setting, and it
     * is wired here because this is the first point at which it is known that the path is really
     * running. Without it that path is at the mercy of the device's report rate. */
    if (view_lead_is_active()) {
        mouse_look_use_frame_clock_smoothing();
    }

    /* The controls screen is patched whatever the keyboard axis did, a repair rather than a
     * reordering. The screen carries three widgets: the mouse sensitivity slider, the free
     * look check box and the sideways walking check box. Only the last of them has anything to do
     * with the keyboard axis, and gating all three on it meant that a build where one signature
     * missed lost the sensitivity slider and the free look switch as well, while the log blamed a
     * key nobody had asked about. input_menu_install offers the sideways box only when the feature
     * behind it is really there, which is the question it should have been asking. */
    if (input_state.sites.read_absolute_axis == NULL) {
        log_warning("the keyboard turn axis did not resolve, so sideways walking has no key to be "
                    "driven from and its check box is left off the controls screen. The mouse "
                    "sensitivity slider and the free look switch are not affected.");
    }
    input_menu_install();

    /* AFTER the controls screen, because that screen is the other writer of these two keys and
     * this only makes an edit from somewhere else arrive sooner. */
    input_switches_install();
}

/* What the log says the live control scheme is, once everything is in. */
static void report_control_mode(void)
{
    log_info("the live control mode is %s. Mouse look on (%.3f deg per mouse count, banked per "
             "frame=%d), strafe %s (inverted=%d, turns the body=%d, %.0f ms settle, %.0f deg/s "
             "cap). Sideways movement is the engine's own walk or run, so it matches the gait. "
             "Driven in Stand only; Sidle and FixedJump are excluded, and hanging, shimmy, death, "
             "turret and swimming the engine excludes itself.",
             free_look_is_enabled() ? "FREE LOOK (the mouse turns the camera, the body turns "
                                      "toward its travel)"
                                    : "MOUSE LOOK (the mouse turns the body, the camera follows)",
             (double)mouse_look_degrees_per_count(), mouse_look_is_accumulating() ? 1 : 0,
             input_config()->strafe ? "on" : "off",
             input_config()->strafe_invert ? 1 : 0,
             input_config()->strafe_turns_body ? 1 : 0,
             (double)(input_config()->strafe_settle_seconds * MILLISECONDS_PER_SECOND),
             (double)input_config()->strafe_turn_rate);
    if (steer_lean_is_active()) {
        log_info("the upper body leans into the turn. A held KEY uses the ENGINE'S OWN number: "
                 "that cell ACCUMULATES, so a key climbs 12, 26, 42, 60, 80, 102 to the 120 deg/s "
                 "clamp over seven substeps, which is 1.0 up to 10.0 degrees of chest and is the "
                 "engine's own ease-in. Under the MOUSE the same cell is not a rate: its only way "
                 "down is an outright store of zero, taken on any substep whose frame carried no "
                 "report from the device, so the twist collapses to centre and climbs back many "
                 "times a second. SteerLeanFromHand=%d decides which of the two drives the pose. "
                 "The chest is skipped while the auto-aim claims it.",
                 (int)(input_config()->steer_lean_from_hand ? 1 : 0));
    } else {
        log_info("SteerLean=0, so neither node is written here and the twist the ORIGINAL computed "
                 "for this substep stands. With RestoreTurnRate=1 that cell is not cleared, so the "
                 "upper body is not centred: it still carries the engine's own turn, mouse "
                 "included.");
    }
    steer_log_configure(input_config()->steer_log);

    if (input_config()->restore_turn_rate) {
        log_info("the engine's turn cell gets the real rate back (clamped to its own 120 deg/s) "
                 "instead of a zero, so the speed penalty on turning is the engine's again. It "
                 "does NOT reach the follow camera: bapview_updateCam overwrites that cell with "
                 "its own wrap difference before either of its tests, so the penalty ladder is "
                 "all this buys. The view still turns as fast as the hand does; "
                 "the double integration is taken out in phase 7. RestoreTurnRate=0 reverts it.");
    } else {
        log_info("RestoreTurnRate=0, the turn cell is zeroed as before, so turning costs no speed "
                 "and the follow camera stays on its rigid arm");
    }
}

void enhanced_input_install(void)
{
    log_init("enhanced_input", false);

    if (input_state.installed) {
        return;
    }
    if (!host_image_resolve()) {
        log_error("no 32-bit host image, mouse look and strafe stay OFF");
        return;
    }

    input_config_load();

    /* Strafe WITHOUT mouse look is impossible, a byte finding rather than a matter of taste:
     * turnWheel (+0x2A4) is the ONLY turn channel. Mouse and keyboard exclude each other in the
     * original, but both land there. Turning the keyboard axis into strafing means clearing
     * turnWheel, which clears the mouse with it. Without mouse look a character would be left
     * that cannot turn at all. */
    if (input_config()->strafe && !input_config()->mouse_look) {
        log_warning("Strafe=1 requires MouseLook=1, because turnWheel is the only turn channel, "
                    "so strafe is switched OFF");
        input_config_set_strafe(false);
    }
    if (!input_config()->mouse_look) {
        /* MouseLook is the master switch, so nothing below this line runs, including the check
         * boxes on the controls screen. Both of them drive settings that need this DLL's two phase
         * thunks, which are not installed here, so the screen is left exactly as it shipped rather
         * than given switches that could not do anything. */
        log_info("MouseLook=0, the original tank controls are untouched, and the controls screen "
                 "gets no check boxes: sideways walking and free look both need the phase thunks, "
                 "which are not installed in this mode");
        return;
    }

    if (!player_sites_resolve(&input_state.sites)) {
        return;
    }
    if (input_config()->strafe && input_state.sites.read_absolute_axis == NULL) {
        input_config_set_strafe(false);
    }
    if (!input_config()->strafe) {
        log_info("strafe is off, so the keyboard turn axis still turns the player, at %.0f deg/s "
                 "(KeyTurnRate). It is folded into the same view step the mouse uses rather than "
                 "left in the engine's turn cell, because that cell has to be cleared to keep the "
                 "mouse from being integrated twice.",
                 (double)input_config()->key_turn_rate);
    }

    strafe_walk_bind(input_state.sites.set_node_yaw,
                     input_state.sites.player_pointer,
                     input_config()->strafe_turns_body,
                     input_config()->strafe_settle_seconds,
                     input_config()->strafe_turn_rate);

    /* The hand rate may only take over on substeps where no turn KEY is held, and the only way to
     * know that is the absolute axis reader. If it did not resolve, the axis reads zero forever
     * and every held key would be mistaken for a mouse substep, which would flatten the engine's
     * own ease-in on the one input that never needed this. So a missing reader takes the feature
     * away rather than letting it run on an answer it cannot get. */
    if (input_config()->steer_lean_from_hand && input_state.sites.read_absolute_axis == NULL) {
        log_warning("the keyboard turn axis did not resolve, so the upper body keeps following "
                    "the engine's own turn cell. A held key cannot be told from a mouse substep "
                    "without that reader, and guessing would flatten the keyboard's ease-in.");
    }
    steer_lean_bind(input_state.sites.set_node_yaw, input_config()->steer_lean,
                    input_config()->steer_lean_from_hand &&
                        input_state.sites.read_absolute_axis != NULL);
    steer_lean_set_test_degrees(input_config()->steer_lean_test_degrees);

    if (!swap_phase_pointers()) {
        return;
    }

    input_state.installed = true;

    install_features();
    report_control_mode();
}

/* ==============================================================================================
 * What the rest of the DLL is allowed to ask this file
 *
 * Three answers, and they exist so that the switch layer in input_switches.c can refuse a setting
 * whose machinery is not there without keeping a second copy of the install state. The setters
 * themselves are over there: neither of them patches a byte of the host, and none of this file's
 * thunk state is theirs to hold.
 * ============================================================================================ */
bool enhanced_input_is_active(void)
{
    return input_state.installed;
}

bool enhanced_input_keyboard_axis_resolved(void)
{
    return input_state.sites.read_absolute_axis != NULL;
}

void enhanced_input_forget_pending_travel(void)
{
    input_state.pending_valid          = false;
    input_state.pending_travel_degrees = 0.0f;
}
