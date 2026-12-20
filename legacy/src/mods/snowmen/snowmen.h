/* snowmen.h: snowmen stand about in the levels that have snow.
 *
 * Twenty to forty in each level, at fixed spots out in the open beside a wall, with a carrot for a
 * nose, a scarf and a top hat. Only the picture changes: nobody can touch one, walk into one or
 * hide behind one, and a shot goes through. They do not need the snow to be on.
 *
 * One switch, [snowmen] Snowmen, off unless the settings file says 1, read again about once a
 * second so the developer menu's row takes effect while the game runs. It is this machine's own
 * picture, in a multiplayer session too, and the spots are the same for everybody. With the switch
 * off the hook this DLL places only forwards to the engine.
 *
 *   snowman_shape.c   one snowman
 *   snowman_spots.c   where they stand, level by level
 *   snowman_light.c   the light on the floor one stands on
 *   snowmen.c         the detour on fx_thingDraw, and which are drawn
 */
#ifndef SNOWMEN_SNOWMEN_H
#define SNOWMEN_SNOWMEN_H

/* Resolves the locations, places the hook and reads the settings. */
void snowmen_install(void);

#endif /* SNOWMEN_SNOWMEN_H */
