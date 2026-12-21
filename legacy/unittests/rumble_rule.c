/* rumble_rule.c: the controller rumbles for a hit and a Force push, and for nothing else.
 *
 * The case that matters most is the quiet one. A savegame with less health than the player has now
 * is a drop like any other to a reader of the health alone, and a pad that shakes at every load is
 * a fault the player notices at once.
 */
#include "unittest.h"

#include "rumble_rule.h"

#define POLL 8u

static float heavy;
static float light;

static void step(rumble_state_t *state, int32_t health, float flash, bool pushing, float charge,
                 uint32_t ms)
{
    const rumble_sample_t sample = { true, health, flash, pushing, charge };

    rumble_rule_step(state, &sample, ms, &heavy, &light);
}

int main(void)
{
    static const rumble_sample_t gone = { false, 0, 0.0f, false, 0.0f };
    rumble_state_t               state = { 0 };
    float                        scratch;
    uint32_t                     ran;
    uint32_t                     i;

    ut_section("a hit");
    step(&state, 100, 0.0f, false, 0.0f, POLL);
    ut_check(heavy == 0.0f && light == 0.0f, "the first health seen is no hit");
    step(&state, 95, RUMBLE_FLASH_PEAK, false, 0.0f, POLL);
    scratch = heavy;
    ut_check(heavy > 0.0f && light > 0.0f, "a drop with the bar's flash is felt");
    for (ran = 0; heavy > 0.0f && ran < 2000u; ran += POLL) {
        step(&state, 95, RUMBLE_FLASH_PEAK, false, 0.0f, POLL);
    }
    ut_check(ran > 50u && ran < 500u, "and ends by itself while the bar still flashes");
    step(&state, 55, RUMBLE_FLASH_PEAK, false, 0.0f, POLL);
    ut_check(heavy > scratch && heavy <= 1.0f, "a big hit is stronger than a scratch");
    step(&state, 54, RUMBLE_FLASH_PEAK, false, 0.0f, POLL);
    ut_check(heavy > scratch, "a scratch right after it does not cut it down");

    ut_section("the flash a few instructions behind the health");
    state = (rumble_state_t){ 0 };
    step(&state, 100, 0.0f, false, 0.0f, POLL);
    step(&state, 80, 0.0f, false, 0.0f, POLL);
    ut_check(heavy == 0.0f, "a drop without it waits");
    step(&state, 80, RUMBLE_FLASH_PEAK, false, 0.0f, POLL);
    ut_check(heavy > 0.0f, "and is felt once it arrives");

    ut_section("what is not a hit");
    state = (rumble_state_t){ 0 };
    step(&state, 100, 0.0f, false, 0.0f, POLL);
    for (i = 0; i < 40u; ++i) {
        step(&state, 30, 0.0f, false, 0.0f, POLL);
        ut_check(heavy == 0.0f, "a savegame with less health is not felt");
    }
    step(&state, 30, RUMBLE_FLASH_PEAK, false, 0.0f, POLL);
    ut_check(heavy == 0.0f, "nor later, when the bar flashes for something else");
    step(&state, 60, RUMBLE_FLASH_PEAK, false, 0.0f, POLL);
    ut_check(heavy == 0.0f, "healing is not felt");
    rumble_rule_step(&state, &gone, POLL, &heavy, &light);
    step(&state, 10, RUMBLE_FLASH_PEAK, false, 0.0f, POLL);
    ut_check(heavy == 0.0f, "nor is the first health after a level without a player");

    ut_section("death");
    step(&state, 0, RUMBLE_FLASH_PEAK, false, 0.0f, POLL);
    ut_check(heavy == 1.0f && light == 1.0f, "is all the pad has");

    ut_section("a Force push");
    state = (rumble_state_t){ 0 };
    step(&state, 100, 0.0f, false, 0.0f, POLL);
    step(&state, 100, 0.0f, true, 0.0f, POLL);
    scratch = light;
    ut_check(scratch > 0.0f, "an empty one is felt a little");
    step(&state, 100, 0.0f, true, 0.0f, 1000u);
    ut_check(light == 0.0f, "one push is one pulse, however long its animation runs");
    step(&state, 100, 0.0f, false, 0.0f, POLL);
    step(&state, 100, 0.0f, true, 1.0f, POLL);
    ut_check(light > scratch && light > heavy, "a full one is stronger, and mostly the light motor");

    ut_section("the strength setting");
    ut_check(rumble_rule_motor(1.0f, 1.0f) == 65535u, "all of it is the motor's most");
    ut_check(rumble_rule_motor(1.0f, 0.0f) == 0u, "0 is still");
    ut_check(rumble_rule_motor(5.0f, 5.0f) == 65535u, "out of range is held");
    return ut_summary("rumble rule");
}
