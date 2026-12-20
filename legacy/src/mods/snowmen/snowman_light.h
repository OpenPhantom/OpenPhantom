/* snowman_light.h: the light on one corner of the level's floor, as the engine works it out. */
#ifndef SNOWMEN_SNOWMAN_LIGHT_H
#define SNOWMEN_SNOWMAN_LIGHT_H

#include <stdbool.h>
#include <stdint.h>

/* Finds the engine's routine and the level it is playing. False, with the reason logged, when
 * either did not resolve. */
bool snowman_light_resolve(void);

/* The place of the level's corner `corner`, and the light there for snow, 0 to 1 a channel: half
 * of the light's colour is taken out of it, so that he is white in a yellow street. False when no
 * level is loaded or it has no such corner. */
bool snowman_corner(uint32_t corner, float at[3]);
bool snowman_light(uint32_t corner, float light[3]);

#endif /* SNOWMEN_SNOWMAN_LIGHT_H */
