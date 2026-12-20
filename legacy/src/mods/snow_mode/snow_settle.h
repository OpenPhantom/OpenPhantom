/* snow_settle.h: snow that settles, [snow_mode] Settle, and the clock it runs on.
 *
 * A level's floors start bare and turn white over about 90 seconds, and the flakes thicken from
 * none to all of them over about 30. The clock counts the seconds a level has been played with
 * snow live: it starts again at every level start and save load, told by the engine's own level
 * start broadcast, and when Snow goes from off to on. It steps
 * with the flakes' own gated step, so it stands still while the game is paused. It runs whether
 * or not Settle is on, so switching Settle on in the middle of a level shows that level's age.
 */
#ifndef SNOW_MODE_SNOW_SETTLE_H
#define SNOW_MODE_SNOW_SETTLE_H

#include <stdbool.h>
#include <stdint.h>

/* Finds the two level start calls. False, said in the log, when either does not resolve or the
 * two do not go to one function. */
bool snow_settle_resolve(void);

/* The two calls, where they go, and what each is to go to instead. `which` is 0 or 1. */
uintptr_t   snow_settle_call(uint32_t which);
uintptr_t   snow_settle_target(void);
const void *snow_settle_hook(void);

/* Both calls stand redirected and the flakes' step is there to run the clock on. */
void snow_settle_activate(void);

/* How many level starts the broadcast has carried, for telling one level from the next. 0 while
 * the redirects are not in place. */
uint32_t snow_settle_levels(void);

/* Starts the clock again at zero. */
void snow_settle_restart(void);

/* Once per live level frame, with the flakes' gated step for that frame. */
void snow_settle_tick(float seconds);

/* How far the floors and the flakes have settled, 0 to 1, for `settle` the switch's state: 1
 * while it is off, and 1 when the clock cannot run, which the log says once. */
float snow_settle_floor_factor(bool settle);
float snow_settle_flake_factor(bool settle);

#endif /* SNOW_MODE_SNOW_SETTLE_H */
