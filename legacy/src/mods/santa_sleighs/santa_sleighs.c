/* santa_sleighs.c: see santa_sleighs.h. */
#include "santa_sleighs.h"

#include "sleigh_ride.h"
#include "sleigh_vehicles.h"

#include "common/host_image.h"
#include "common/logging.h"
#include "common/model_view.h"
#include "common/world_draw.h"

#include <stdbool.h>

void santa_sleighs_install(void)
{
    static bool tried;
    bool        vehicles;
    bool        ride;

    if (tried) {
        return;
    }
    tried = true;
    log_init("santa_sleighs", false);
    if (!host_image_resolve()) {
        log_error("no 32-bit host image, so no sleighs");
        return;
    }
    if (!world_draw_resolve() || !model_view_resolve()) {
        log_warning("a location the sleighs need did not resolve, nothing is installed");
        return;
    }
    vehicles = sleigh_vehicles_install();
    ride     = sleigh_ride_install();
    log_info("installed: vehicles as sleighs %s, a sleigh to fly %s. Off unless [santa_sleighs] "
             "Vehicles=1 or Ride=1, read again about once a second; the one to fly is for single "
             "player",
             vehicles ? "yes" : "NO", ride ? "yes" : "NO");
}
