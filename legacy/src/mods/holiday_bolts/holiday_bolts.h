/* holiday_bolts.h: blaster bolts are red and green in turn.
 *
 * Every bolt of a blaster, the player's, an enemy's and a droid's, is drawn as a glowing streak,
 * one red and the next green. Rockets, thrown things, lightning and the force push keep their own
 * look. Only the picture changes: the aim, the speed, the sound and the damage are the game's own.
 *
 * One switch, [holiday_bolts] HolidayBolts, off unless the settings file says 1, read again about
 * once a second so the developer menu's row takes effect while the game runs. It is this machine's
 * own picture, in a multiplayer session too. With the switch off the hook this DLL places only
 * forwards to the engine.
 *
 *   bolt_colour.c     which models are bolts, and which colour each one has
 *   bolt_shape.c      the streak
 *   holiday_bolts.c   the detour on rdMesh_draw, and the streak drawn in the bolt's place
 */
#ifndef HOLIDAY_BOLTS_HOLIDAY_BOLTS_H
#define HOLIDAY_BOLTS_HOLIDAY_BOLTS_H

/* Resolves the locations, places the hook and reads the settings. */
void holiday_bolts_install(void);

#endif /* HOLIDAY_BOLTS_HOLIDAY_BOLTS_H */
