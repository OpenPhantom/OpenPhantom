/* rumble.c: see rumble.h. */
#include "rumble.h"

#include "rumble_rule.h"

#include "common/ini.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/numeric.h"
#include "common/signature.h"

#include <windows.h>
#include <xinput.h>

#include <stddef.h>

#define RUMBLE_SECTION     "controller_input"
#define STRENGTH_DEFAULT   1.0f
#define SETTINGS_EVERY_MS  1000u

/* After a gap this long, a load or a pad plugged in, the health is taken as it is found. */
#define SAMPLE_GAP_MS      400u

#define X 0x00

/* --- 0x00459EDC  the damage routine, behind its own test for a missing status --------------------
 *   A1 <status> 8B 08 2B 4D 08        the health, the status block's first word, less the damage
 *   8B 15 <status> 89 0A
 *   A1 <status> 83 38 00 7D 0C        held at 0
 *   8B 0D <status> C7 01 00 00 00 00
 *   C7 05 <flash> 00 00 40 40         the health bar's flash target, 3.0             (+0x2A)
 * It starts past the routine's head, which the developer menu's god mode may have written over. */
static const uint8_t SIG_DAMAGE[] = {
    0xA1, X, X, X, X, 0x8B, 0x08, 0x2B, 0x4D, 0x08, 0x8B, 0x15, X, X, X, X, 0x89, 0x0A,
    0xA1, X, X, X, X, 0x83, 0x38, 0x00, 0x7D, 0x0C, 0x8B, 0x0D, X, X, X, X,
    0xC7, 0x01, 0x00, 0x00, 0x00, 0x00, 0xC7, 0x05, X, X, X, X, 0x00, 0x00, 0x40, 0x40
};
static const uint8_t MSK_DAMAGE[] = {
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF,
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF
};
#define DAMAGE_STATUS 0x01u
#define DAMAGE_FLASH  0x2Au

/* --- 0x0044BD06  the end of the Force push's start --------------------------------------------
 *   8B 0D <player> C7 81 C0 02 00 00 00 00 00 00   the meter emptied, its charge kept at +0x2C4
 *   6A 04 6A 71                                    the push's animation
 *   8B 15 <player> 8B 42 0C 50 E8 <rel32> 83 C4 0C
 *   8B 0D <player> C7 41 64 <routine>              the action in the player's record (+0x2F) */
static const uint8_t SIG_PUSH[] = {
    0x8B, 0x0D, X, X, X, X, 0xC7, 0x81, 0xC0, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x6A, 0x04, 0x6A, 0x71, 0x8B, 0x15, X, X, X, X, 0x8B, 0x42, 0x0C, 0x50,
    0xE8, X, X, X, X, 0x83, 0xC4, 0x0C, 0x8B, 0x0D, X, X, X, X, 0xC7, 0x41, 0x64, X, X, X, X
};
static const uint8_t MSK_PUSH[] = {
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0
};
#define PUSH_PLAYER  0x02u
#define PUSH_ROUTINE 0x2Fu

#undef X

_Static_assert(sizeof SIG_DAMAGE == sizeof MSK_DAMAGE, "mask length");
_Static_assert(sizeof SIG_PUSH == sizeof MSK_PUSH, "mask length");

/* In the player's record. */
#define PLAYER_ACTION 0x064u
#define PLAYER_CHARGE 0x2C4u

static struct {
    bool           resolved;
    bool           enabled;
    float          strength;
    uint32_t       status_cell;    /* holds the status block's address, or 0 */
    uint32_t       flash_cell;
    uint32_t       player_cell;    /* holds the player record's address */
    uint32_t       push_routine;
    ULONGLONG      settings_at;
    ULONGLONG      sampled_at;
    rumble_state_t rule;
    WORD           heavy;          /* what the pad was last told */
    WORD           light;
} rumble;

static bool resolve(void)
{
    uintptr_t damage = signature_find_unique(SIG_DAMAGE, MSK_DAMAGE, sizeof SIG_DAMAGE);
    uintptr_t push = signature_find_unique(SIG_PUSH, MSK_PUSH, sizeof SIG_PUSH);

    if (damage == 0 || push == 0 ||
        !memory_read_image_cell(damage + DAMAGE_STATUS, sizeof(uint32_t), &rumble.status_cell) ||
        !memory_read_image_cell(damage + DAMAGE_FLASH, sizeof(float), &rumble.flash_cell) ||
        !memory_read_image_cell(push + PUSH_PLAYER, sizeof(uint32_t), &rumble.player_cell) ||
        !memory_read_u32(push + PUSH_ROUTINE, &rumble.push_routine)) {
        log_warning("rumble: the damage routine (%08X) or the Force push (%08X) did not resolve, "
                    "so the controller never rumbles", (unsigned)damage, (unsigned)push);
        return false;
    }
    log_info("rumble: the player's status is read through %08X, the health bar's flash at %08X, "
             "the player through %08X; nothing is written", (unsigned)rumble.status_cell,
             (unsigned)rumble.flash_cell, (unsigned)rumble.player_cell);
    return true;
}

static void read_settings(void)
{
    const bool enabled = ini_read_bool(RUMBLE_SECTION, "Rumble", false);
    float      strength = ini_read_float(RUMBLE_SECTION, "RumbleStrength", STRENGTH_DEFAULT);

    if (!numeric_is_finite(strength)) {
        strength = STRENGTH_DEFAULT;
    }
    rumble.strength = numeric_clamp(strength, 0.0f, 1.0f);
    if (enabled != rumble.enabled) {
        rumble.enabled = enabled;
        log_info("Rumble=%d (RumbleStrength=%.2f): the controller %s", enabled ? 1 : 0,
                 (double)rumble.strength,
                 enabled ? "rumbles when the player is hurt and on a Force push" : "stays still");
    }
}

void rumble_install(void)
{
    rumble.resolved = resolve();
    if (rumble.resolved) {
        read_settings();
        rumble.settings_at = GetTickCount64();
    }
}

static void take_sample(rumble_sample_t *out)
{
    uint32_t status = 0;
    uint32_t player = 0;
    uint32_t action = 0;

    out->known = memory_try_read_u32(rumble.status_cell, &status) && status != 0u &&
                 memory_try_read(status, &out->health, sizeof out->health) &&
                 memory_try_read(rumble.flash_cell, &out->health_flash, sizeof(float)) &&
                 memory_try_read_u32(rumble.player_cell, &player) && player != 0u &&
                 memory_try_read_u32(player + PLAYER_ACTION, &action) &&
                 memory_try_read(player + PLAYER_CHARGE, &out->push_charge, sizeof(float));
    out->pushing = out->known && action == rumble.push_routine;
}

static void set_motors(uint32_t slot, WORD heavy, WORD light)
{
    XINPUT_VIBRATION motors;

    if (heavy == rumble.heavy && light == rumble.light) {
        return;                      /* told once, since each call goes out to the pad */
    }
    motors.wLeftMotorSpeed  = heavy;
    motors.wRightMotorSpeed = light;
    if (XInputSetState((DWORD)slot, &motors) == ERROR_SUCCESS) {
        rumble.heavy = heavy;
        rumble.light = light;
    }
}

void rumble_poll(uint32_t slot, bool allowed)
{
    ULONGLONG       now = GetTickCount64();
    ULONGLONG       elapsed = now - rumble.sampled_at;
    rumble_sample_t sample = { 0 };
    float           heavy = 0.0f;
    float           light = 0.0f;

    if (!rumble.resolved) {
        return;
    }
    if (now - rumble.settings_at >= SETTINGS_EVERY_MS) {
        rumble.settings_at = now;
        read_settings();
    }
    if (rumble.enabled && allowed) {
        if (elapsed <= SAMPLE_GAP_MS) {
            take_sample(&sample);
        }
        rumble_rule_step(&rumble.rule, &sample, (uint32_t)elapsed, &heavy, &light);
    } else {
        ZeroMemory(&rumble.rule, sizeof rumble.rule);
    }
    rumble.sampled_at = now;
    set_motors(slot, rumble_rule_motor(heavy, rumble.strength),
               rumble_rule_motor(light, rumble.strength));
}

void rumble_pad_lost(void)
{
    rumble.heavy = 0;
    rumble.light = 0;
    ZeroMemory(&rumble.rule, sizeof rumble.rule);
}
