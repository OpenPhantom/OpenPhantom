/* print_pool_tally.c: see print_pool_tally.h. */
#include "print_pool_tally.h"

#include <stddef.h>

bool print_pool_tally_step(print_pool_tally_t *tally, uintptr_t level, float clock,
                           uint32_t freed, uint32_t *ended)
{
    bool over = false;

    if (tally == NULL || ended == NULL) {
        return false;
    }
    *ended = 0u;
    /* The comparison is false for a NaN on either side, so a clock that cannot be read as a number
     * never ends a level on its own. */
    if (level != tally->level || clock < tally->clock - PRINT_POOL_TALLY_BACK) {
        over = tally->level != 0u;
        *ended = tally->freed;
        tally->level = level;
        tally->freed = 0u;
    }
    tally->clock = clock;
    if (level != 0u) {
        tally->freed += freed;
    }
    return over;
}
