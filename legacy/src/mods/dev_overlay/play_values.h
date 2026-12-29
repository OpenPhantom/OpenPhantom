/* play_values.h: the two switches of the Gameplay group, and whether a session runs.
 *
 * The rows read and write them here and the pause reads its own here, out of memory. The file is
 * read again when it has changed, so a value edited by hand arrives without a restart.
 *
 * Internal to dev_overlay.
 */
#ifndef DEV_OVERLAY_PLAY_VALUES_H
#define DEV_OVERLAY_PLAY_VALUES_H

#include <stdbool.h>
#include <stdint.h>

typedef enum play_switch {
    PLAY_PAUSE_AWAY = 0,      /* [gameplay] PauseOnFocusLoss */
    PLAY_SKIP_LOGOS,          /* [fmv_player] SkipLogos, which that DLL reads */
    PLAY_SWITCH_COUNT
} play_switch_t;

/* Reads the file. Called once at install and then by the tick. */
void play_values_load(void);

/* Once a frame: reads the file again when its time of writing has moved, and asks four times a
 * second whether a multiplayer session runs. `now_ms` is GetTickCount's. */
void play_values_tick(uint32_t now_ms);

bool play_switch_get(play_switch_t which);

/* Keeps the value and writes it. False when the file could not be written; the value stands for
 * this run all the same. */
bool play_switch_set(play_switch_t which, bool on);

/* Whether the last look at the note saw a session. */
bool play_in_session(void);

#endif /* DEV_OVERLAY_PLAY_VALUES_H */
