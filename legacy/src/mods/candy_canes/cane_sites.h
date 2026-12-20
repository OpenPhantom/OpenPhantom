/* cane_sites.h: where the engine draws a blade's glow and puts its light.
 *
 * The blade itself is a mesh, and common/model_mesh.h has that. Nothing here writes. The patterns
 * are resolved once at install.
 */
#ifndef CANDY_CANES_CANE_SITES_H
#define CANDY_CANES_CANE_SITES_H

#include <stdbool.h>
#include <stdint.h>

/* halo_draw(object, slot): one card of glow from the pool, drawn between two vertices of a node's
 * mesh. */
typedef void (__cdecl *halo_draw_fn_t)(void *object, int32_t slot);
#define HALO_DRAW_PROLOGUE 9u
#define HALO_SIZE          0x1Cu   /* the stride at 0x00439AC4 */
#define HALO_SLOTS         32u     /* as many as fit before the pool's count at 0x006C5214 */
#define HALO_COLOUR        0x18u   /* 0x00RRGGBB, stored at 0x00439914 */

/* baplight_applyLight(level, pool, light). It copies the light whole, so a colour need only stand
 * in it for the call. */
typedef void (__cdecl *apply_light_fn_t)(void *level, uint32_t pool, void *light);
#define LIGHT_COLOUR       0x3Cu   /* float[3], the +0x254 stored at 0x00449A28 less 0x218 */

typedef struct cane_sites {
    uintptr_t halo_draw;       /* 0x00439AB6 */
    uintptr_t halos;           /* the pool, 0x006C4E88 */
    uintptr_t light_call;      /* 0x00449C62, the blade's light put back each frame */
    uintptr_t apply_light;     /* 0x00406860, where that call goes */
} cane_sites_t;

/* Resolves the table and fills `out`. False, with the reason logged, when any location did not
 * resolve; nothing may then be installed. */
bool cane_sites_resolve(cane_sites_t *out);

#endif /* CANDY_CANES_CANE_SITES_H */
