/* focus_pause.h: the game waits while another window has the keyboard.
 *
 * In a window or borderless the game plays on when the player clicks away, with nobody at the
 * controls. With [gameplay] PauseOnFocusLoss=1 the simulation is held on the engine's own pause
 * flag, the animations with it, and the engine's own pair of routines stops and resumes every
 * sound and voice, as its pause menu does. The music is imuse_fix's and has a switch there.
 *
 * Never in a multiplayer session, and never over a pause that is already in force: a menu or a
 * level being loaded holds the same flag for reasons of its own.
 */
#ifndef DEV_OVERLAY_FOCUS_PAUSE_H
#define DEV_OVERLAY_FOCUS_PAUSE_H

#include <stdbool.h>
#include <stdint.h>

void focus_pause_install(void);

/* Whether the pause itself can be used. The sounds are a part it can do without. */
bool focus_pause_is_available(void);

/* Once a frame. `now_ms` is GetTickCount's. */
void focus_pause_tick(uint32_t now_ms);

/* Another window has to keep the keyboard this long before the game waits, so that a window that
 * only flashes past does not stop it. */
#define FOCUS_PAUSE_AFTER_MS 200u

typedef struct focus_pause_state {
    bool     away;        /* the keyboard is elsewhere, since `since` */
    uint32_t since;
    bool     held;
} focus_pause_state_t;

/* What the pause is to be after one more look, with no engine in it. `wanted` is the switch and
 * no session, `ours` whether the game has the keyboard, `runs` whether the game would be running
 * if this did not hold it. */
bool focus_pause_decide(focus_pause_state_t *state, bool wanted, bool ours, bool runs,
                        uint32_t now_ms);

#endif /* DEV_OVERLAY_FOCUS_PAUSE_H */
