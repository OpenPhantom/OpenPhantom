/* print_pool_tally.h: how many print slots the repair freed in one level, said once per level.
 *
 * The repair sweeps every frame and must not log every frame, so it adds up what it frees and
 * hands the sum on when the level it was freed in is over. A level is over when the world record
 * the engine keeps for it is a different one, or when that record's clock reads well below what it
 * did a frame ago: a new level's clock starts at 0 and counts up while the level runs, so a reload
 * into a record at the same address still starts a new count. framerate_fix's MoverSubstepClock
 * lets that clock run up to a substep ahead and come back, so a step back of less than
 * PRINT_POOL_TALLY_BACK seconds is not a new level.
 */
#ifndef PRINT_POOL_TALLY_H
#define PRINT_POOL_TALLY_H

#include <stdbool.h>
#include <stdint.h>

/* A tenth of a second, a little over three of the engine's 1/32 s substeps. */
#define PRINT_POOL_TALLY_BACK 0.1f

typedef struct print_pool_tally {
    uintptr_t level;   /* the world record of the level being counted, 0 for none */
    float     clock;   /* its clock the last frame it was seen */
    uint32_t  freed;   /* slots freed in it so far */
} print_pool_tally_t;

/* One frame: `level` and `clock` as the engine has them now and `freed` the slots this frame's
 * sweep freed. Answers true when the level counted until now is over and it had a record, and
 * then `*ended` is what was freed in it, 0 included. A frame with no level counts nothing. */
bool print_pool_tally_step(print_pool_tally_t *tally, uintptr_t level, float clock,
                           uint32_t freed, uint32_t *ended);

#endif /* PRINT_POOL_TALLY_H */
