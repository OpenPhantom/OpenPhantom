/* trade_pickup_rule.c: which script a pickup handed over by a conversation runs.
 *
 * The named cases are every place in the eleven levels where a script spawns a pickup, by the
 * class, the placement's own script and the script it is given.
 */
#include "unittest.h"

#include "trade_pickup_rule.h"

#include <stddef.h>
#include <stdint.h>

typedef struct handover {
    const char *where;
    int32_t     class_id;
    int32_t     own;
    int32_t     asked;
    int32_t     expected;
} handover_t;

static const handover_t HANDOVERS[] = {
    { "Mos Espa, both tooth traders",          0x11,   0,  69, TRADE_PICKUP_OWN_SCRIPT },
    { "the duel level's tooth trader",         0x11,  15,  30, TRADE_PICKUP_OWN_SCRIPT },
    { "the race level's thermal detonator",    0x14,  37,  44, TRADE_PICKUP_OWN_SCRIPT },
    { "the race level's blaster",              0x11,  44,  44,  44 },
    { "the race level's health",               0x0E,  44,  44,  44 },
    { "the race level's bacta",                0x0D, 141, 141, 141 },
    { "the assault level's grenades",          0x16,   0,   0,   0 },
    { "the assault level's rockets",           0x13,   0,   0,   0 },
    { "the city's bacta",                      0x0D,   0,   0,   0 },
    { "the garden's chain gun",                0x12,   0,   0,   0 },
    { "the palace's thermal detonator",        0x14,   0,   0,   0 }
};

static void every_handover_in_the_game(void)
{
    size_t i;

    ut_section("every pickup a script hands over in the game");
    for (i = 0; i < sizeof HANDOVERS / sizeof HANDOVERS[0]; ++i) {
        const handover_t *h = &HANDOVERS[i];

        ut_checkf(trade_pickup_script(h->class_id, h->own, h->asked) == h->expected,
                  "%s", h->where);
    }
}

static void the_boundaries(void)
{
    ut_section("the boundaries");
    ut_check(trade_pickup_script(0, 3, 69) == 69,
             "a podracer part is class 0 and keeps the script that collects it");
    ut_check(trade_pickup_script(2, 3, 69) == 69, "a character keeps the script it is given");
    ut_check(trade_pickup_script(TRADE_PICKUP_CLASS_FIRST - 1, 3, 69) == 69,
             "the class below the pickups is left alone");
    ut_check(trade_pickup_script(TRADE_PICKUP_CLASS_FIRST, 3, 69) == TRADE_PICKUP_OWN_SCRIPT,
             "the first pickup class is covered");
    ut_check(trade_pickup_script(TRADE_PICKUP_CLASS_LAST, 3, 69) == TRADE_PICKUP_OWN_SCRIPT,
             "the last pickup class is covered");
    ut_check(trade_pickup_script(TRADE_PICKUP_CLASS_LAST + 1, 3, 69) == 69,
             "the class above the pickups is left alone");
    ut_check(trade_pickup_script(0x11, -1, 69) == 69,
             "a pickup without a script of its own keeps the one it is given");
    ut_check(trade_pickup_script(0x11, 3, TRADE_PICKUP_OWN_SCRIPT) == TRADE_PICKUP_OWN_SCRIPT,
             "a request for the placement's own script stays one");
}

int main(void)
{
    every_handover_in_the_game();
    the_boundaries();
    return ut_summary("trade pickup rule");
}
