/* sleigh_bells.h: the bells on the sleigh that is driven. */
#ifndef SANTA_SLEIGHS_SLEIGH_BELLS_H
#define SANTA_SLEIGHS_SLEIGH_BELLS_H

/* Finds the engine's sound routines, once at install. Without them the bells are silent. */
void sleigh_bells_resolve(void);

/* One shake at `at`, when the player gets in or out or the sleigh arrives. */
void sleigh_bells_ring(const float at[3]);

/* Once a step while it is driven, with its speed in units a second and the step in seconds: a
 * shake each time it has gone far enough. */
void sleigh_bells_along(const float at[3], float speed, float step);

#endif /* SANTA_SLEIGHS_SLEIGH_BELLS_H */
