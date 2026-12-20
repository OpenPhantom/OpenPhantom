/* sleigh_vehicles.h: the game's vehicles drawn as sleighs, behind the key Vehicles. */
#ifndef SANTA_SLEIGHS_SLEIGH_VEHICLES_H
#define SANTA_SLEIGHS_SLEIGH_VEHICLES_H

#include <stdbool.h>

/* Places the detour on rdMesh_draw. Needs world_draw_resolve and model_view_resolve. False, with
 * the reason logged, when it could not be placed. */
bool sleigh_vehicles_install(void);

#endif /* SANTA_SLEIGHS_SLEIGH_VEHICLES_H */
