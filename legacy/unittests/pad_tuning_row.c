/* pad_tuning_row.c: the controller's three numbers of the Controls group, against the real module.
 *
 * What would be silent if it were wrong: a dead zone written past the range its DLL holds it to, so
 * the file and the pad disagree, or the two sticks' rows writing each other's key. The writes go to
 * this test program's own settings file, beside it.
 */
#include "unittest.h"

#include "pad_tuning_row.h"

#include "common/ini.h"

#include <math.h>
#include <stdbool.h>

static bool near(float value, float wanted)
{
    return fabsf(value - wanted) < 0.0001f;
}

int main(void)
{
    ut_section("each key written clamped and read back");
    ut_check(walk_deadzone_row_set(-0.01f) && near(walk_deadzone_row_get(), 0.0f),
             "a dead zone one step under the least is written as 0");
    ut_check(walk_deadzone_row_set(0.91f) && near(walk_deadzone_row_get(), 0.9f),
             "and one step over the most as 0.9");
    ut_check(rumble_strength_row_set(1.01f) && near(rumble_strength_row_get(), 1.0f),
             "a rumble one step over the most is written as 1");
    ut_check(rumble_strength_row_set(-0.01f) && near(rumble_strength_row_get(), 0.0f),
             "and one under the least as 0");
    ut_check(look_deadzone_row_set(NAN) && near(look_deadzone_row_get(), PAD_DEADZONE_STANDARD),
             "a value that is not a number is written as the standard");

    ut_section("the two sticks");
    ut_check(walk_deadzone_row_set(0.10f) && look_deadzone_row_set(0.40f) &&
                 near(ini_read_float("enhanced_input", "PadDeadzone", -1.0f), 0.10f) &&
                 near(ini_read_float("controller_input", "Deadzone", -1.0f), 0.40f),
             "the left stick's row writes enhanced_input's key and the right one's "
             "controller_input's");
    return ut_summary("controller number rows");
}
