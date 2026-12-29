/* quick_load.h: loads the game's own quick save on a key.
 *
 * The game saves on F5, into the first slot, and says so in its readme, but has no key to
 * load that save again. This adds one, F9 unless [gameplay] QuickLoadKey names another. The load is
 * the engine's own, the one its Load screen makes, done between two frames.
 *
 * Refused while no level runs, while the game is paused or the player is dead, in a multiplayer
 * session, and when the save is missing or is not one this version of the game can read. The engine
 * finds that out only after it has dropped the running level.
 */
#ifndef DEV_OVERLAY_QUICK_LOAD_H
#define DEV_OVERLAY_QUICK_LOAD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void quick_load_install(void);

/* Whether the engine's side of it resolved. */
bool quick_load_is_available(void);

/* Asks for the load, from the key or the row. It is done at the start of the next frame. */
void quick_load_ask(void);

/* A level is on and the player is on their feet. */
bool quick_load_level_is_played(void);

/* A key went down with the panel shut. Asks for the load when it is the key and a level is played,
 * and says whether the message was taken. `repeat` is a key that was down already. */
bool quick_load_take(int32_t virtual_key, bool repeat);

/* The start of a frame, after the wait: does what was asked for. */
void quick_load_frame(void);

/* The key: 0 for none. Binding refuses what the panel and the placement mode need, and says so. */
int32_t quick_load_key(void);
bool    quick_load_key_is(int32_t virtual_key);
bool    quick_load_key_bind(int32_t virtual_key);

#define QUICK_LOAD_HEADER_SIZE 0x18u

/* Whether these are the first QUICK_LOAD_HEADER_SIZE bytes of a save this game reads. */
bool quick_load_header_is_good(const uint8_t *bytes, size_t size);

#endif /* DEV_OVERLAY_QUICK_LOAD_H */
