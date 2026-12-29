/* level_loop_rule.c: which sound placed in a level is meant to run without a break.
 *
 * The named cases are the shipped levels' own places, by flag word, interval, random wait, count
 * of files, and whether the same level loops the same sound elsewhere.
 */
#include "unittest.h"

#include "level_loop_rule.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct placed_sound {
    const char *where;
    uint32_t    flags;
    float       interval;
    float       jitter;
    uint32_t    variants;
    bool        looped_elsewhere;
    bool        expected;
} placed_sound_t;

static const placed_sound_t PLACES[] = {
    { "Otoh Gunga, the rumble in the first tube",    0x002u, 0.0f, 0.0f, 0u, true,  true  },
    { "Otoh Gunga, a rumble that loops already",     0x212u, 0.0f, 0.0f, 0u, true,  false },
    { "Otoh Gunga, the drip, now and then",          0x002u, 2.0f, 6.0f, 2u, false, false },
    { "Otoh Gunga, a music state",                   0x008u, 0.0f, 0.0f, 0u, true,  false },
    { "Otoh Gunga, a music sequence",                0x400u, 0.0f, 0.0f, 0u, true,  false },
    { "the Federation ship, techamb5",               0x002u, 0.0f, 0.0f, 0u, true,  true  },
    { "Coruscant, wind1",                            0x002u, 0.0f, 0.0f, 0u, true,  true  },
    { "the gardens, wind1, looped nowhere there",    0x002u, 0.0f, 0.0f, 0u, false, false },
    { "the last level, tmstatic, no distance",       0x001u, 0.0f, 0.0f, 0u, false, false }
};

static void every_kind_of_place(void)
{
    size_t i;

    ut_section("the shipped levels' own places");
    for (i = 0; i < sizeof PLACES / sizeof PLACES[0]; ++i) {
        const placed_sound_t *p = &PLACES[i];

        ut_check(level_loop_is_missing(p->flags, p->interval, p->jitter, p->variants,
                                       p->looped_elsewhere) == p->expected, p->where);
    }
}

static void each_condition_alone(void)
{
    ut_section("each condition refuses by itself");
    ut_check(level_loop_is_missing(0x002u, 0.0f, 0.0f, 1u, true), "one file is no choice");
    ut_check(!level_loop_is_missing(0x002u, 0.0f, 0.0f, 2u, true), "a choice of files");
    ut_check(!level_loop_is_missing(0x002u, 1.0f, 0.0f, 0u, true), "an interval");
    ut_check(!level_loop_is_missing(0x002u, 0.0f, 1.0f, 0u, true), "a random wait");
    ut_check(!level_loop_is_missing(0x001u, 0.0f, 0.0f, 0u, true), "no distance bit");
}

static void what_counts_as_looped(void)
{
    ut_section("what counts as looped elsewhere");
    ut_check(level_loop_is_looped(0x212u), "a looping sound file");
    ut_check(!level_loop_is_looped(0x002u), "a file that plays once");
    ut_check(!level_loop_is_looped(0x018u), "music is no file, whatever its bits");
    ut_check(!level_loop_is_looped(0x410u), "nor is a music sequence");
}

int main(void)
{
    every_kind_of_place();
    each_condition_alone();
    what_counts_as_looped();
    return ut_summary("level loop rule");
}
