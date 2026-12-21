/* water_depth.c: a swimmer in a pool whose water is let out. */
#include "unittest.h"

#include "water_depth.h"

#include <math.h>
#include <stdbool.h>

/* One step of the engine's swim tick: the feet go 0.72 under the surface it is told of, and the
 * swim goes on while the real surface is half a unit over them. */
static bool swims_on(float *feet, float surface, float floor)
{
    *feet += water_depth_surface(surface - *feet, floor - *feet) - 0.72f;
    return surface - *feet >= 0.5f;
}

static bool near_to(float a, float b)
{
    return fabsf(a - b) < 0.001f;
}

int main(void)
{
    float feet = 4.28f;
    float surface = 5.0f;
    bool  swimming = true;
    int   steps = 0;

    ut_section("deep water");
    ut_check(water_depth_surface(0.72f, -4.0f) == 0.72f, "the engine's own answer is passed on");
    ut_check(water_depth_surface(0.72f, 0.4f) == 0.72f,
             "over a shelf the feet reach into as well, as in the game");
    ut_check(water_depth_surface(3.4e38f, 0.0f) == 3.4e38f, "and where there is no water");
    ut_check(water_depth_surface(0.72f, 3.4e38f) == 0.72f, "and where there is no floor");

    ut_section("water let out of a pool");
    while (swimming && steps < 1000) {
        surface -= 0.03f;                         /* the floor is at 0 */
        swimming = swims_on(&feet, surface, 0.0f);
        ++steps;
    }
    ut_check(!swimming && steps < 200, "the swim ends");
    ut_check(near_to(feet, 0.0f), "with the feet on the floor and not under it");
    ut_check(surface > 0.0f && surface < 0.25f, "while the last of the water is still going");

    ut_section("water that drops further in one step than it is deep");
    feet = -0.4f;
    ut_check(!swims_on(&feet, -0.5f, 0.0f) && near_to(feet, 0.0f), "ends the same way");
    return ut_summary("water depth");
}
