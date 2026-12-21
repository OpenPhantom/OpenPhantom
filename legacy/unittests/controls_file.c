/* controls_file.c: a player's controls saved to a file and loaded back, against the real module.
 *
 * What would be silent if it were wrong is a player's controls lost or mixed: a binding the saved
 * file did not have left behind after a load, a setting outside the controls carried along, a
 * game setting such as the resolution touched, or a broken file loaded over good bindings. Every
 * file here is one of this test's own beside it.
 */
#include "unittest.h"

#include "controls_file.h"
#include "pad_layout_file.h"

#include <windows.h>

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static char game[MAX_PATH];
static char patch[MAX_PATH];
static char saved[MAX_PATH];
static controls_paths_t paths;

static void write_text(const char *path, const char *text)
{
    FILE *file = fopen(path, "wb");

    if (file != NULL) {
        fputs(text, file);
        fclose(file);
    }
}

static int number(const char *key)
{
    return (int)GetPrivateProfileIntA("options", key, -1, game);
}

static void setting(const char *section, const char *key, char *out, size_t size)
{
    (void)GetPrivateProfileStringA(section, key, "", out, (DWORD)size, patch);
}

static bool section_present(const char *path, const char *section)
{
    char text[64];

    return GetPrivateProfileSectionA(section, text, (DWORD)sizeof text, path) > 0u;
}

/* A played obi.ini: keyboard rows, pad rows, the resolution and a section of another program. */
static void players_game(void)
{
    write_text(game, "[options]\r\nscreen_width=1920\r\n0KEY=4355\r\n1KEY=28160\r\n2KEY=65535\r\n"
                     "JOYENABLE=1\r\nX0JOY=513\r\nX1JOY=258\r\nK0JOY=1809\r\nK1JOY=65535\r\n"
                     "\r\n[other]\r\nleft=alone\r\n");
}

static void players_patch(void)
{
    write_text(patch, "[enhanced_input]\r\nFreeLook=1\r\nMouseDegreesPerCount=0.075\r\n"
                      "[controller_input]\r\nLookSensitivity=5500.0\r\n"
                      "[multiplayer]\r\nChatKey=Y\r\n"
                      "[dev_overlay]\r\nNoFog=1\r\n");
}

/* A different set, as on another computer: other rows, and a group the player's file lacks. */
static void other_game(void)
{
    write_text(game, "[options]\r\nscreen_width=640\r\nJOYENABLE=0\r\n0KEY=7940\r\n1KEY=4355\r\n2KEY=20480\r\n"
                     "3KEY=65535\r\nX0JOY=258\r\nV0JOY=779\r\nK0JOY=1553\r\nK1JOY=2322\r\n"
                     "K2JOY=65535\r\n\r\n[other]\r\nleft=alone\r\n");
    write_text(patch, "[enhanced_input]\r\nFreeLook=0\r\nMouseDegreesPerCount=0.050\r\n"
                      "[controller_input]\r\nLookSensitivity=4000.0\r\n"
                      "[multiplayer]\r\nChatKey=T\r\n"
                      "[dev_overlay]\r\nNoFog=0\r\n");
}

static void test_save(void)
{
    char text[64];

    ut_section("saving the player's controls");
    players_game();
    players_patch();
    (void)DeleteFileA(saved);
    ut_check(controls_file_save(&paths) == CONTROLS_FILE_OK, "a save is accepted");
    ut_check(GetPrivateProfileIntA("openphantom_controls", "Version", 0, saved) == 1,
             "and the file says what it is");
    ut_check(GetPrivateProfileIntA("keyboard", "1KEY", -1, saved) == 28160 &&
                 GetPrivateProfileIntA("keyboard", "2KEY", -1, saved) == 65535,
             "the keyboard rows are in it, the end of the table included");
    ut_check(GetPrivateProfileIntA("pad", "X0JOY", -1, saved) == 513 &&
                 GetPrivateProfileIntA("pad", "JOYENABLE", -1, saved) == 1,
             "the pad rows and the pad's switch are in it");
    ut_check(GetPrivateProfileIntA("pad", "screen_width", -1, saved) == -1 &&
                 GetPrivateProfileIntA("keyboard", "screen_width", -1, saved) == -1,
             "the resolution is not a control and stays out");
    (void)GetPrivateProfileStringA("enhanced_input", "MouseDegreesPerCount", "", text,
                                   sizeof text, saved);
    ut_check(strcmp(text, "0.075") == 0, "the patch's mouse speed is in it, as the text it was");
    (void)GetPrivateProfileStringA("multiplayer", "ChatKey", "", text, sizeof text, saved);
    ut_check(strcmp(text, "Y") == 0, "and the chat key");
    ut_check(!section_present(saved, "dev_overlay"),
             "the fog switch is not a control, so its section is not in the file at all");
    ut_check(GetFileAttributesA("controls_file_test.saved.ini.new") == INVALID_FILE_ATTRIBUTES,
             "and nothing is left beside the file");
}

static void test_load(void)
{
    char text[64];

    ut_section("loading them on another set of controls");
    other_game();
    ut_check(controls_file_load(&paths, false) == CONTROLS_FILE_OK, "a load is accepted");
    ut_check(number("0KEY") == 4355 && number("1KEY") == 28160 && number("2KEY") == 65535,
             "the keyboard rows are the saved ones");
    ut_check(number("3KEY") == -1, "and a row the saved file did not have is gone");
    ut_check(number("X0JOY") == 513 && number("X1JOY") == 258 && number("K0JOY") == 1809 &&
                 number("K1JOY") == 65535 && number("JOYENABLE") == 1,
             "the pad rows are the saved ones");
    ut_check(number("V0JOY") == -1 && number("K2JOY") == -1,
             "and a pad group the saved file lacks is gone, so the game fills it as it did");
    ut_check(number("screen_width") == 640, "the resolution of this computer is left alone");
    (void)GetPrivateProfileStringA("other", "left", "", text, sizeof text, game);
    ut_check(strcmp(text, "alone") == 0, "and so is a section of another program");
    setting("enhanced_input", "FreeLook", text, sizeof text);
    ut_check(strcmp(text, "1") == 0, "free look is the saved setting");
    setting("controller_input", "LookSensitivity", text, sizeof text);
    ut_check(strcmp(text, "5500.0") == 0, "and the pad's look speed");
    setting("dev_overlay", "NoFog", text, sizeof text);
    ut_check(strcmp(text, "0") == 0, "a setting outside the controls is untouched");
}

static void test_keyboard_built_in(void)
{
    ut_section("a save made with the game's own keyboard layout");
    write_text(game, "[options]\r\nX0JOY=513\r\n");
    ut_check(controls_file_save(&paths) == CONTROLS_FILE_OK, "a save with no keyboard rows");
    other_game();
    ut_check(controls_file_load(&paths, false) == CONTROLS_FILE_OK &&
                 number("0KEY") == -1 && number("2KEY") == -1,
             "loaded, every keyboard row is gone, so the game's own layout is back");
    ut_check(number("JOYENABLE") == -1 && number("X0JOY") == 513,
             "the pad's switch the file did not carry is gone too, so the game's default of on "
             "is back");
}

static void test_refused(void)
{
    ut_section("files that are not saved controls");
    other_game();
    (void)DeleteFileA(saved);
    ut_check(controls_file_load(&paths, false) == CONTROLS_FILE_MISSING &&
                 number("3KEY") == 65535,
             "with no file, the answer says so and nothing is changed");
    write_text(saved, "[keyboard]\r\n0KEY=1\r\n[pad]\r\nX0JOY=1\r\n");
    ut_check(controls_file_load(&paths, false) == CONTROLS_FILE_NOT_CONTROLS &&
                 number("0KEY") == 7940 && number("X0JOY") == 258,
             "a file without the heading this writes is refused before anything is written");
    write_text(saved, "[openphantom_controls]\r\nVersion=1\r\n[keyboard]\r\n0KEY=abc\r\n"
                      "1KEY=4355\r\n200KEY=5\r\n[pad]\r\nX0JOY=70000\r\nK0JOY=1553\r\n");
    ut_check(controls_file_load(&paths, false) == CONTROLS_FILE_OK && number("0KEY") == -1 &&
                 number("200KEY") == -1 && number("X0JOY") == -1 && number("1KEY") == 4355,
             "a value that is not a binding, and a row past the table, are never written");
    ut_check(controls_file_save(NULL) == CONTROLS_FILE_WRITE_FAILED &&
                 controls_file_load(NULL, false) == CONTROLS_FILE_WRITE_FAILED,
             "and no paths at all are refused");
}

static void test_ps1_kept(void)
{
    ut_section("the PlayStation layout's kept bindings");
    players_game();
    ut_check(controls_file_save(&paths) == CONTROLS_FILE_OK, "the player's own set is saved");
    ut_check(pad_layout_file_set_ps1(game, false) && section_present(game, PAD_LAYOUT_KEPT_SECTION),
             "with the layout switched on, the player's bindings wait aside");
    ut_check(controls_file_save(&paths) == CONTROLS_FILE_OK, "that set is saved as well");
    ut_check(controls_file_load(&paths, false) == CONTROLS_FILE_OK &&
                 pad_layout_file_is_ps1(game) && section_present(game, PAD_LAYOUT_KEPT_SECTION),
             "loading the layout again keeps them aside, so switching it off still works");
    players_game();
    (void)controls_file_save(&paths);
    ut_check(pad_layout_file_set_ps1(game, false) &&
                 controls_file_load(&paths, false) == CONTROLS_FILE_OK &&
                 !section_present(game, PAD_LAYOUT_KEPT_SECTION) && number("X0JOY") == 513,
             "loading the player's own set drops them, so an older set never comes back over it");
}

static void test_wine(void)
{
    ut_section("under Wine");
    write_text(game, "[options]\r\nP0JOY=781\r\nP1JOY=1038\r\n");
    (void)controls_file_save(&paths);
    ut_check(controls_file_load(&paths, true) == CONTROLS_FILE_OK && number("P0JOY") == 5133,
             "D-pad up bound to walking is left unbound, as the installer does");
    ut_check(controls_file_load(&paths, false) == CONTROLS_FILE_OK && number("P0JOY") == 781,
             "and on Windows it is loaded as saved");
    write_text(game, "[options]\r\nX0JOY=513\r\n");
    (void)controls_file_save(&paths);
    ut_check(controls_file_load(&paths, true) == CONTROLS_FILE_OK && number("P0JOY") == 5133 &&
                 number("P2JOY") == 271,
             "a file with no D-pad rows gets the built in ones with up left out");
}

int main(void)
{
    (void)GetFullPathNameA("controls_file_test.game.ini", sizeof game, game, NULL);
    (void)GetFullPathNameA("controls_file_test.patch.ini", sizeof patch, patch, NULL);
    (void)GetFullPathNameA("controls_file_test.saved.ini", sizeof saved, saved, NULL);
    paths.game  = game;
    paths.patch = patch;
    paths.saved = saved;
    test_save();
    test_load();
    test_keyboard_built_in();
    test_refused();
    test_ps1_kept();
    test_wine();
    (void)DeleteFileA(game);
    (void)DeleteFileA(patch);
    (void)DeleteFileA(saved);
    return ut_summary("controls file");
}
