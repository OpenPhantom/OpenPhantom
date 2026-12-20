/* santa_sleighs.h: the game's vehicles drawn as Santa's sleighs, and a sleigh for the player to
 * ride.
 *
 * Two switches that need nothing of each other. `Vehicles` is a picture: a vehicle moves, shoots and
 * is hit as it always did. `Ride` parks a sleigh the player can fly (sleigh_ride.h). The sleighs are
 * built in code. README.md has the whole account.
 */
#ifndef SANTA_SLEIGHS_SANTA_SLEIGHS_H
#define SANTA_SLEIGHS_SANTA_SLEIGHS_H

#define SLEIGH_SECTION "santa_sleighs"

/* Finds the engine's locations and places the detours. Both switches off, they only forward. */
void santa_sleighs_install(void);

#endif /* SANTA_SLEIGHS_SANTA_SLEIGHS_H */
