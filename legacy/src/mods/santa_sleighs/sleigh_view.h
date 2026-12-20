/* sleigh_view.h: the camera behind the sleigh in flight. */
#ifndef SANTA_SLEIGHS_SLEIGH_VIEW_H
#define SANTA_SLEIGHS_SLEIGH_VIEW_H

#include "ride_sites.h"

#include <stdbool.h>

/* Places the detour. Without it the sleigh flies under the level's own cameras. */
bool sleigh_view_install(const ride_sites_t *sites);

/* Whether the camera is behind the sleigh from now on, and where its nose points in degrees. */
void sleigh_view_follow(bool follow, float nose);

#endif /* SANTA_SLEIGHS_SLEIGH_VIEW_H */
