/* fog_open_fade.c: where the fog fades in from when a level's opening window closes.
 *
 * The opening window holds the fog away, or at a band of its own, for LevelOpenSeconds; when it
 * ends the band fades to the level's target from a start point. Until 1.0.2 that start was twice
 * the level's AUTHORED band, which with the field of view coupling is far beyond where the level
 * is heading, and the race swept in from 20..64 for about eight seconds at every start. Split from
 * fog_regime.c, which sits at its size limit; this is the one rule of the window that is pure.
 */
#include "unittest.h"

#include "fog_regime.h"

/* Where the fog fades in from when the level's opening window closes. The race authors 10..32 and,
 * coupled to the field of view, heads for 6.65..21.29; the old start was twice the authored band,
 * 20..64, and the band swept in from there for about eight seconds at every start. */
static void test_the_opening_fade_start(void)
{
    const fog_regime_band_t authored = { 10.0f, 32.0f };
    const fog_regime_band_t target   = { 6.65f, 21.29f };
    const fog_regime_band_t held     = { 30.0f, 60.0f };
    const fog_regime_band_t hidden   = { 4000.0f, 5000.0f };
    fog_regime_band_t       out;

    ut_section("where the fog fades in from after the opening window");
    fog_regime_open_fade_from(&held, true, &target, &out);
    ut_check(out.start == held.start && out.end == held.end,
             "a window that held a band of its own hands that band on, so nothing jumps");
    fog_regime_open_fade_from(&hidden, false, &target, &out);
    ut_near(out.start, 13.3, 1e-4, "a window that hid the fog starts the fade at twice the target");
    ut_near(out.end, 42.58, 1e-3, "at both ends");
    ut_check(out.start != authored.start * 2.0f && out.end != authored.end * 2.0f,
             "and not at twice the authored band, the 20..64 the race used to sweep in from");
    ut_check(out.end > out.start, "the band it starts from is a band, its end past its start");
    fog_regime_open_fade_from(&out, false, &target, &out);
    ut_near(out.start, 13.3, 1e-4, "the output may be the window band itself, read before written");
}

int main(void)
{
    test_the_opening_fade_start();
    return ut_summary("fog opening fade");
}
