/* support_text.c: what the support file blanks out before a player posts it. */
#include "unittest.h"

#include "support_text.h"

#include <stdio.h>
#include <string.h>

static void redacts(const char *from, const char *to, const char *what)
{
    char line[256];

    (void)snprintf(line, sizeof line, "%s", from);
    support_text_redact(line);
    ut_check(strcmp(line, to) == 0, what);
}

static void ini(support_ini_t *state, const char *from, const char *to, const char *what)
{
    char line[256];
    bool kept;

    (void)snprintf(line, sizeof line, "%s", from);
    kept = support_text_ini_line(state, line);
    ut_check(kept == (to != NULL) && (to == NULL || strcmp(line, to) == 0), what);
}

int main(void)
{
    support_ini_t state = { { 0 } };

    ut_section("a user name in a path");
    redacts("host C:\\Users\\Ana Lee\\Games\\WMAIN.EXE\n",
            "host C:\\Users\\*******\\Games\\WMAIN.EXE\n", "is blanked, spaces and all");
    redacts("at /home/deck/.steam", "at /home/****/.steam", "on Linux too");
    redacts("Z:\\home\\deck\\x and c:/users/bob/y", "Z:\\home\\****\\x and c:/users/***/y",
            "every one of them on a line, with either slash and in any case");
    redacts("in C:\\Users\\Bob then more", "in C:\\Users\\*** then more",
            "a path that ends with it loses no more than the name");
    redacts("C:\\Program Files\\LucasArts", "C:\\Program Files\\LucasArts",
            "a path without one stays as it is");

    ut_section("an internet address");
    redacts("from 203.0.113.4:27960 now", "from ***********:27960 now",
            "is blanked, its port kept");
    redacts("8.8.8.8", "*******", "at the very start and end of a line");
    redacts("on 127.0.0.1:27960 and 0.0.0.0", "on 127.0.0.1:27960 and 0.0.0.0",
            "the machine's own is nobody's");
    redacts("3.500 1.0.2 300.1.1.1 1.2.3.4.5", "3.500 1.0.2 300.1.1.1 1.2.3.4.5",
            "numbers and versions stay");

    ut_section("an ini file");
    ini(&state, "; a comment\r\n", NULL, "comments are left out");
    ini(&state, "\r\n", NULL, "blank lines are left out");
    ini(&state, "[snow_mode]\r\n", "[snow_mode]\r\n", "a heading is kept");
    ini(&state, "PlayerName=5\r\n", "PlayerName=5\r\n", "a setting is kept");
    ini(&state, "[multiplayer]\r\n", "[multiplayer]\r\n", "the multiplayer's too");
    ini(&state, "PlayerName=Anna\r\n", "PlayerName=****\r\n", "but not who the player is");
    ini(&state, "MenuServer=1.2.3.4\r\n", "MenuServer=*******\r\n", "nor where they connect");
    ini(&state, "SessionName=\r\n", "SessionName=\r\n", "one that is not set is shown so");
    ini(&state, "Slots=4\r\n", "Slots=4\r\n", "the rest is kept");
    return ut_summary("support text");
}
