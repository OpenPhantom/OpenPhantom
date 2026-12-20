/* jingle_bells.h: a lightsaber and a pickup jingle.
 *
 * Every swing of the player's blade has a short shake of sleigh bells under it, and everything the
 * player picks up rings twice. The game's own sounds are played as before; the bells come on top.
 * They are made in code when they are first needed, with no recording in them.
 *
 * One switch, [jingle_bells] Bells, off unless the settings file says 1, read again about once a
 * second so the developer menu's row takes effect while the game runs. Only this machine hears
 * them, in a multiplayer session too. With the switch off the hooks only forward to the engine.
 *
 *   bell_sound.c     the samples
 *   bell_sites.c     where the engine starts a swing, takes a pickup and plays a wave
 *   jingle_bells.c   the two detours and the playing
 */
#ifndef JINGLE_BELLS_JINGLE_BELLS_H
#define JINGLE_BELLS_JINGLE_BELLS_H

/* Resolves the locations, places the hooks and reads the settings. */
void jingle_bells_install(void);

#endif /* JINGLE_BELLS_JINGLE_BELLS_H */
