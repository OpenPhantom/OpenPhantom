/* snow_sites.h: every engine location snow mode reads, calls or redirects, found by pattern.
 *
 * Nothing here writes. The patterns are resolved once at install and the cells, functions and
 * call sites they name are read out of operands into one record. A half of the feature whose
 * locations did not all resolve is reported unavailable and the other half may still stand. The
 * draw layer and the projection are resolved by common/world_draw.c and common/world_project.c
 * from here, so their sites are logged with the rest.
 */
#ifndef SNOW_MODE_SNOW_SITES_H
#define SNOW_MODE_SNOW_SITES_H

#include <stdbool.h>
#include <stdint.h>

/* The engine's draw layer and projection are common/world_draw.h's and common/world_project.h's;
 * this record holds what snow mode reads or redirects beyond them. */
typedef struct snow_engine {
    /* The draw layer both halves need: the world submission call, and the depth compare cell the
     * floors relax while they draw (common/world_project.h). */
    uintptr_t                    submit_call;     /* E8 of bapvrt_submitWorld's one call */
    uintptr_t                    submit_target;   /* bapvrt_submitWorld, 0x0041B070 */
    volatile uint32_t           *z_compare;       /* the depth compare cell */

    /* The floors: the opaque world face call. 0 when it did not resolve. */
    uintptr_t                    face_call;
    uintptr_t                    face_target;     /* drawNGon, 0x00487260 */
} snow_engine_t;

/* Resolves the table and fills `out`. `draw` says whether the shared draw layer both halves
 * need resolved; `floors` and `flakes` whether each half's own locations did. */
void snow_sites_resolve(snow_engine_t *out, bool *draw, bool *floors, bool *flakes);

#endif /* SNOW_MODE_SNOW_SITES_H */
