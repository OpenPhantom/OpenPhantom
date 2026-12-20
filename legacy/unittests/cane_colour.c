/* cane_colour.c: the colours of a candy cane, against the real cane_colour.c. */
#include "unittest.h"

#include "cane_colour.h"

#include <stdbool.h>
#include <stdint.h>

#define NAME_SIZE 36u

static bool mostly(const float *colour, int channel)
{
    int k;

    for (k = 0; k < 3; ++k) {
        if (k != channel && !(colour[channel] > 1.5f * colour[k])) {
            return false;
        }
    }
    return true;
}

static void test_the_stripes(void)
{
    ut_section("stripes");
    ut_check(mostly(cane_colour_stripe("obiwan2.3do", NAME_SIZE, false), 0) &&
                 mostly(cane_colour_stripe("lpquigon.3do", NAME_SIZE, false), 0),
             "red for everybody");
    ut_check(mostly(cane_colour_stripe("obiwan2.3do", NAME_SIZE, true), 2) &&
                 mostly(cane_colour_stripe("OBINPC.3DO", NAME_SIZE, true), 2),
             "in the blade's own colours, blue for Obi-Wan");
    ut_check(mostly(cane_colour_stripe("lpquigon.3do", NAME_SIZE, true), 1) &&
                 mostly(cane_colour_stripe("lquinpc1.3do", NAME_SIZE, true), 1),
             "green for Qui-Gon");
    ut_check(mostly(cane_colour_stripe("sithjedi.3do", NAME_SIZE, true), 0) &&
                 mostly(cane_colour_stripe("", NAME_SIZE, true), 0), "and red for the rest");
    ut_check(mostly(cane_colour_stripe("obiwan2.3do", 2u, true), 0),
             "a name is not read past its end");
}

static void test_the_glow(void)
{
    uint32_t red = cane_colour_glow(CANE_GLOW_BLUE, false);

    ut_section("glow");
    ut_check(red == cane_colour_glow(CANE_GLOW_GREEN, false) && (red >> 16) == 0xFFu &&
                 (red & 0xFFu) < 0x80u, "a red cane glows red whoever holds it");
    ut_check(cane_colour_glow(CANE_GLOW_BLUE, true) == CANE_GLOW_BLUE &&
                 cane_colour_glow(CANE_GLOW_GREEN, true) == CANE_GLOW_GREEN,
             "one in the blade's colours keeps its glow");
    ut_check(cane_colour_glow(0x00FD9940u, false) == 0x00FD9940u &&
                 cane_colour_glow(0x00FFFFFFu, false) == 0x00FFFFFFu,
             "a glow that is no lightsaber's is left alone");
}

int main(void)
{
    test_the_stripes();
    test_the_glow();
    return ut_summary("the candy cane's colours");
}
