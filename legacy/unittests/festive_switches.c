/* festive_switches.c: the button that turns the Festive group on or off, against the real
 * dev_overlay/festive_switches.c.
 *
 * The rule is driven over a list of the test's own: a press turns on what is off, turns all off
 * only when all are on, and leaves alone what has no DLL. Then the real list is held to what it may
 * and may not cover. No test process loads the DLLs, so the real button is unoffered here. */
#include "unittest.h"

#include "festive_switches.h"
#include "snow_row.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static bool     on[3];
static bool     there[3] = { true, true, true };
static bool     stuck;
static uint32_t writes;

static bool get_a(void) { return on[0]; }
static bool get_b(void) { return on[1]; }
static bool get_c(void) { return on[2]; }
static bool there_a(void) { return there[0]; }
static bool there_b(void) { return there[1]; }
static bool there_c(void) { return there[2]; }

static bool put(uint32_t i, bool enabled)
{
    ++writes;
    if (stuck && i == 0u) {
        return false;
    }
    on[i] = enabled;
    return true;
}

static bool set_a(bool enabled) { return put(0u, enabled); }
static bool set_b(bool enabled) { return put(1u, enabled); }
static bool set_c(bool enabled) { return put(2u, enabled); }

static const festive_switch_t LIST[] = {
    { get_a, set_a, there_a }, { get_b, set_b, there_b }, { get_c, set_c, there_c }
};

static void start(bool a, bool b, bool c)
{
    on[0] = a;
    on[1] = b;
    on[2] = c;
    writes = 0;
}

static void test_the_press(void)
{
    ut_section("one press for all of them");
    start(false, false, false);
    ut_check(!festive_all_on(LIST, 3u) && festive_press(LIST, 3u) && on[0] && on[1] && on[2],
             "with all off it turns all on");
    ut_check(festive_all_on(LIST, 3u) && festive_press(LIST, 3u) && !on[0] && !on[1] && !on[2],
             "with all on it turns all off");
    start(true, false, true);
    ut_check(!festive_all_on(LIST, 3u) && festive_press(LIST, 3u) && on[0] && on[1] && on[2],
             "with one off it turns that one on");
    ut_check(writes == 1u, "and writes nothing for the two that were on");
}

static void test_a_dll_that_is_missing(void)
{
    ut_section("a feature without its DLL");
    start(false, true, true);
    there[0] = false;
    ut_check(festive_all_on(LIST, 3u), "does not keep the others from counting as all on");
    ut_check(festive_press(LIST, 3u) && !on[0] && !on[1] && !on[2] && writes == 2u,
             "and its key is not written");
    there[1] = false;
    there[2] = false;
    ut_check(!festive_any_offered(LIST, 3u) && !festive_all_on(LIST, 3u),
             "with none there the button has nothing to turn on");
    there[0] = there[1] = there[2] = true;
    start(false, false, false);
    stuck = true;
    ut_check(!festive_press(LIST, 3u) && on[1] && on[2],
             "a write that does not land is reported and the rest still go through");
    stuck = false;
}

static void test_the_real_list(void)
{
    uint32_t                count = 0;
    uint32_t                i;
    uint32_t                k;
    uint32_t                twice = 0;
    uint32_t                settle = 0;
    const festive_switch_t *list = festive_switches(&count);
    char                    label[64];

    ut_section("what the button covers");
    ut_check(count == 11u, "eleven switches: ten features and the footprints");
    for (i = 0; i < count; ++i) {
        settle += (list[i].set == snow_row_settle_set) ? 1u : 0u;
        for (k = i + 1u; k < count; ++k) {
            twice += (list[i].set == list[k].set || list[i].get == list[k].get) ? 1u : 0u;
        }
    }
    ut_check(twice == 0u, "no two are the same switch");
    ut_check(settle == 0u, "Snow settles is not one of them");
    ut_check(!festive_all_offered(), "unoffered without any of the DLLs");
    festive_all_label(label, sizeof label);
    ut_check(strcmp(label, "Turn everything festive ON") == 0, "its label says what a press does");
}

int main(void)
{
    test_the_press();
    test_a_dll_that_is_missing();
    test_the_real_list();
    return ut_summary("the Festive button");
}
