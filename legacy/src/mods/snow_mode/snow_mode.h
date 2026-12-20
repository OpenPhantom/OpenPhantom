/* snow_mode.h: Christmas snow, falling around the camera and lying on the floors.
 *
 * One switch, [snow_mode] Snow, off unless the settings file says 1, read again about once a
 * second so the developer menu's row takes effect while the game runs. It is this machine's own
 * picture: in a multiplayer session each player turns it on for themselves, and nothing of it
 * reaches the others. With the switch off every hook this DLL places
 * forwards to the engine and does nothing else.
 *
 * The halves:
 *   snow_floor.c   a white layer over every opaque world face that faces upwards, drawn as the
 *                  world is drawn and before anything that stands on it
 *   snow_flakes.c  the falling flakes, drawn once the world and everything see-through in it
 *                  is down and before the HUD
 * Both start from one redirected call, bapvrt_submitWorld's. It runs only in a frame that draws
 * a level; a menu frame never reaches it.
 *
 * Two switches ride on the snow and do nothing while it is not live: [snow_mode] Footprints
 * (snow_footprints.c) and Settle (snow_settle.c).
 */
#ifndef SNOW_MODE_SNOW_MODE_H
#define SNOW_MODE_SNOW_MODE_H

#include <stdbool.h>
#include <stdint.h>

#define SNOW_MODE_SECTION "snow_mode"

/* The camera the world was drawn with this frame, and the eye it puts at its origin. */
typedef struct snow_frame {
    float view[12];
    float eye[3];
} snow_frame_t;

void snow_mode_install(void);

/* Snow is drawn now: switched on and installed, and snow_cover.c not holding it off. */
bool snow_mode_live(void);

/* The settings, as last read. */
uint32_t snow_mode_flakes(void);
float    snow_mode_flake_size(void);
float    snow_mode_fall_speed(void);   /* multiplies the time the flakes step by */
float    snow_mode_floor_cover(void);
bool     snow_mode_settle(void);       /* [snow_mode] Settle */

/* Reads the settings again when a second has passed since the last read.
 * Cheap to call every frame. */
void snow_mode_poll(void);

#endif /* SNOW_MODE_SNOW_MODE_H */
