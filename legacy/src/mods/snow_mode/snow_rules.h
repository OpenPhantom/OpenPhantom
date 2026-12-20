/* snow_rules.h: the arithmetic of the two Festive switches, with no engine in it.
 *
 * Footprints: the numbers the print pass runs with while the switch is on, and when the floor snow
 * is thick enough for them. Settling: how far a level's snow has come
 * since the level began.
 */
#ifndef SNOW_MODE_SNOW_RULES_H
#define SNOW_MODE_SNOW_RULES_H

#include <stdbool.h>
#include <stdint.h>

/* The ground print pool and its sweep are common/print_pool.h. */

/* --- The print pass's numbers ---------------------------------------------------------------
 * The wet window, the age a footstep's wet stamp may have for the step to print: 8.0 as shipped
 * (the float at 0x004A84BC), and so large while the switch is on that every step prints. The
 * print's life, the immediate 4.0 at 0x004385F1, and how many prints one polygon keeps, the
 * `push 2` at 0x0043AA99. */
#define SNOW_PRINT_WINDOW_OFF  8.0f
#define SNOW_PRINT_WINDOW_ON   3.0e38f
#define SNOW_PRINT_LIFE_OFF    4.0f
#define SNOW_PRINT_LIFE_ON     14.0f
#define SNOW_PRINT_CAP_OFF     2u
#define SNOW_PRINT_CAP_ON      6u

/* The least floor snow the prints wait for: FloorCover times the settling floor factor. Prints
 * on bare or barely white ground looked odd in game. */
#define SNOW_PRINT_LEAST_GROUND 0.35f

/* Whether the ground is white enough for prints: `cover` times `settle` is at least
 * SNOW_PRINT_LEAST_GROUND. A NaN in either answers no. */
bool snow_print_ground_ready(float cover, float settle);

/* --- Settling -------------------------------------------------------------------------------
 * Floors start bare and are fully white after SNOW_SETTLE_FLOOR_SECONDS; the flakes thicken from
 * none to all of them over SNOW_SETTLE_FLAKE_SECONDS. */
#define SNOW_SETTLE_FLOOR_SECONDS 90.0f
#define SNOW_SETTLE_FLAKE_SECONDS 30.0f

/* How far a ramp of `span` seconds has come after `elapsed` seconds, 0 to 1. An elapsed time that
 * is not a number, or a span that is not above zero, answers 1: the snow as if settled, never
 * an empty level. */
float snow_ramp(float elapsed, float span);

/* How many of `count` flakes a ramp at `factor` draws: the factor's share rounded up, so the
 * first flake shows at once. A factor that is not a number draws all of them. */
uint32_t snow_ramp_count(uint32_t count, float factor);

/* --- Fades -------------------------------------------------------------------------------
 * `fade` moved toward `target` by `seconds` out of a whole change taking `span` seconds, held to
 * 0 to 1. A fade that is not a number starts at the target; a span not above zero jumps to it. */
float snow_fade_toward(float fade, float target, float seconds, float span);

#endif /* SNOW_MODE_SNOW_RULES_H */
