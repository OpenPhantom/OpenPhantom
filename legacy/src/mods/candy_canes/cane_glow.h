/* cane_glow.h: the glow round a cane and the light it throws on the floor.
 *
 * Both are the engine's own, in the colour of the blade. While the stripes are red the colour is
 * changed for the length of the one call that uses it and put back, so nothing of it stays in the
 * engine's records when the switch goes off.
 */
#ifndef CANDY_CANES_CANE_GLOW_H
#define CANDY_CANES_CANE_GLOW_H

#include "cane_sites.h"

#include <stdbool.h>

/* Places the detour on halo_draw and redirects the light's call. False when either could not be
 * placed; the cane then stands in the blade's own glow or light. */
bool cane_glow_install(const cane_sites_t *sites);

/* Whether the blade's own colours are asked for. */
void cane_glow_set_own(bool own);

#endif /* CANDY_CANES_CANE_GLOW_H */
