/* pad_layout_file.c: the PlayStation controller layout in obi.ini, against the real module.
 *
 * What would be silent if it were wrong is a player's own bindings lost: replaced by the layout
 * with nothing kept, kept twice so the layout overwrites them, or put back with rows missing. Every
 * write goes to a file of this test's own beside it.
 */
#include "unittest.h"

#include "pad_layout_file.h"

#include <windows.h>

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static char path[MAX_PATH];

static void start_with(const char *text)
{
    FILE *file = fopen(path, "wb");

    if (file != NULL) {
        fputs(text, file);
        fclose(file);
    }
}

static int number(const char *key)
{
    return (int)GetPrivateProfileIntA("options", key, -1, path);
}

static bool kept(void)
{
    char text[8];

    return GetPrivateProfileStringA(PAD_LAYOUT_KEPT_SECTION, "Kept", "", text, sizeof text,
                                    path) != 0u;
}

static void own_layout(void)
{
    start_with("[options]\r\nscreen_width=1920\r\nX0JOY=513\r\nX1JOY=258\r\nK0JOY=1809\r\n"
               "K50JOY=12\r\nV0JOY=779\r\n0KEY=4369\r\nJOYENABLE=0\r\n\r\n"
               "[other]\r\nleft=alone\r\n");
}

static void test_round_trip(void)
{
    ut_section("a player's own bindings, on and off again");
    own_layout();
    ut_check(!pad_layout_file_is_ps1(path), "bindings of the player's own are not the layout");
    ut_check(pad_layout_file_set_ps1(path, false) && pad_layout_file_is_ps1(path),
             "turned on, the whole layout is in the file");
    ut_check(number("K0JOY") == 1553 && number("P0JOY") == 781 && number("K42JOY") == 65535,
             "with the numbers the installer used to write, the last row included");
    ut_check(pad_layout_file_enabled(path) == 1, "and the pad switched on");
    ut_check(number("K50JOY") == -1 && number("V0JOY") == -1,
             "a binding the layout has no row for is gone, so nothing of the old one lingers");
    ut_check(number("screen_width") == 1920 && number("0KEY") == 4369,
             "the resolution and the keyboard are not touched");
    ut_check(kept(), "and the player's own are kept aside");

    ut_check(pad_layout_file_set_ps1(path, false) && pad_layout_file_set_own(path, false),
             "turned on once more and then off");
    ut_check(number("X0JOY") == 513 && number("X1JOY") == 258 && number("K0JOY") == 1809 &&
                 number("K50JOY") == 12 && number("V0JOY") == 779,
             "every binding is what it was: the second press did not keep the layout itself");
    ut_check(number("Y0JOY") == -1 && number("K1JOY") == -1,
             "and a binding the player never had is not left behind");
    ut_check(pad_layout_file_enabled(path) == 0, "the pad is switched off again, as it was");
    ut_check(!kept(), "and nothing is kept any more");
}

static void test_changed_after(void)
{
    ut_section("a button changed on the controls screen while the layout is on");
    own_layout();
    (void)pad_layout_file_set_ps1(path, false);
    (void)WritePrivateProfileStringA("options", "K0JOY", "2065", path);
    ut_check(!pad_layout_file_is_ps1(path), "one button changed, and the row reads off");
    ut_check(pad_layout_file_set_ps1(path, false) && pad_layout_file_set_own(path, false) &&
                 number("K0JOY") == 2065 && number("K1JOY") == 2322,
             "on and off again gives back the changed set, the latest one the player had");
}

static void test_nothing_kept(void)
{
    ut_section("a file the old installer wrote the layout into");
    start_with("[options]\r\nscreen_width=1920\r\n");
    (void)pad_layout_file_set_ps1(path, false);
    (void)WritePrivateProfileStringA(PAD_LAYOUT_KEPT_SECTION, NULL, NULL, path);
    ut_check(pad_layout_file_is_ps1(path) && !kept(), "it reads on, with nothing kept aside");
    ut_check(pad_layout_file_set_own(path, false) && number("X0JOY") == -1 &&
                 number("K42JOY") == -1 && number("screen_width") == 1920,
             "turned off, the pad's keys go and the game uses its built in layout");

    start_with("[options]\r\nscreen_width=1920\r\n");
    ut_check(pad_layout_file_set_ps1(path, false) && kept() &&
                 pad_layout_file_set_own(path, false) && number("X0JOY") == -1 &&
                 number("JOYENABLE") == -1 && !kept(),
             "a player who had no pad key at all has none afterwards either");
}

static void test_wine(void)
{
    ut_section("D-pad up under Wine, where it reads as held down");
    start_with("[options]\r\nscreen_width=1920\r\n");
    ut_check(pad_layout_file_set_ps1(path, true) && number("P0JOY") == 5133 &&
                 number("P1JOY") == 1038,
             "the layout is written with D-pad up unbound and the other directions as they are");
    ut_check(pad_layout_file_is_ps1(path), "and it still reads on");
    ut_check(pad_layout_file_set_own(path, true) && number("P0JOY") == 5133 &&
                 number("P1JOY") == 1038 && number("P2JOY") == 271 && number("P3JOY") == 528,
             "off, with no D-pad of the player's own, up stays unbound and the other three are "
             "written with it, since the game reads the group whole");
    start_with("[options]\r\nP0JOY=781\r\nP1JOY=1038\r\n");
    ut_check(pad_layout_file_set_ps1(path, true) && pad_layout_file_set_own(path, true) &&
                 number("P0JOY") == 781 && number("P2JOY") == -1,
             "a D-pad the player did bind comes back the way they bound it");
}

static void test_refused(void)
{
    ut_section("a file that cannot be written");
    own_layout();
    (void)SetFileAttributesA(path, FILE_ATTRIBUTE_READONLY);
    ut_check(!pad_layout_file_set_ps1(path, false) && number("X0JOY") == 513 &&
                 number("K0JOY") == 1809,
             "it says so, and the player's bindings stand as they were");
    (void)SetFileAttributesA(path, FILE_ATTRIBUTE_NORMAL);
    ut_check(!pad_layout_file_set_ps1(NULL, false) && !pad_layout_file_set_own(NULL, false) &&
                 !pad_layout_file_is_ps1(NULL),
             "and no path at all is refused");
}

int main(void)
{
    (void)GetFullPathNameA("pad_layout_test.ini", sizeof path, path, NULL);
    test_round_trip();
    test_changed_after();
    test_nothing_kept();
    test_wine();
    test_refused();
    (void)DeleteFileA(path);
    return ut_summary("pad layout file");
}
