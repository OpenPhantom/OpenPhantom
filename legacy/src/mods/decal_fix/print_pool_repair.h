/* print_pool_repair.h: ground prints keep appearing after the first 256 of a level.
 *
 * Every footprint and wet print goes through one pool of 256 slots, and the engine never frees a
 * static print whose first projection came within its short life. In a long level the pool fills
 * with those, and from then on no print of any kind appears until the next level starts. Once a
 * frame this frees exactly the slots the engine has forgotten, with common/print_pool.c, and says
 * once per level how many it freed. snow_mode sweeps the same pool while its footprints are on; a
 * slot freed twice is freed once, so the two together do what either does alone.
 */
#ifndef PRINT_POOL_REPAIR_H
#define PRINT_POOL_REPAIR_H

#include <stdbool.h>

/* Returns true when the pool resolved and the frame callback stands. */
bool print_pool_repair_install(void);

#endif /* PRINT_POOL_REPAIR_H */
