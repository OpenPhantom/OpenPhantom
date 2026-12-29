/* support_text.c: see support_text.h. */
#include "support_text.h"

#include <string.h>

/* The multiplayer settings that say who the player is or where they connect. */
static const char *const PRIVATE_KEYS[] = {
    "PlayerName", "SessionName", "MenuServer", "Server", "Address", "Bind", "Relay", "Token",
    "Password", "Secret", "Code"
};

static bool is_digit(char c)
{
    return c >= '0' && c <= '9';
}

static bool is_slash(char c)
{
    return c == '/' || c == '\\';
}

/* Everything up to the next slash, quote or line end becomes stars, spaces included: a user name
 * may have one. A name that is not followed by a slash ends at the first space. */
static void star_name(char *at)
{
    size_t length = strcspn(at, "/\\\"\r\n");

    if (!is_slash(at[length])) {
        length = strcspn(at, " \t\"\r\n");
    }
    memset(at, '*', length);
}

/* The length of an a.b.c.d address at `at`, or 0. */
static size_t address_length(const char *at)
{
    size_t   used = 0;
    unsigned part;

    for (part = 0; part < 4u; ++part) {
        size_t   digits = 0;
        unsigned value = 0;

        while (digits < 4u && is_digit(at[used + digits])) {
            value = value * 10u + (unsigned)(at[used + digits] - '0');
            ++digits;
        }
        if (digits == 0u || digits > 3u || value > 255u) {
            return 0;
        }
        used += digits;
        if (part < 3u) {
            if (at[used] != '.') {
                return 0;
            }
            ++used;
        }
    }
    return (at[used] == '.' && is_digit(at[used + 1u])) ? 0 : used;
}

static bool is_public_knowledge(const char *at, size_t length)
{
    return (length == 9u && strncmp(at, "127.0.0.1", 9u) == 0) ||
           (length == 7u && strncmp(at, "0.0.0.0", 7u) == 0);
}

void support_text_redact(char *line)
{
    char *at;

    for (at = line; *at != '\0'; ++at) {
        size_t length;

        if (is_slash(*at)) {
            if (_strnicmp(at + 1, "Users", 5u) == 0 && is_slash(at[6])) {
                star_name(at + 7);
            } else if (strncmp(at + 1, "home", 4u) == 0 && is_slash(at[5])) {
                star_name(at + 6);
            }
            continue;
        }
        if (!is_digit(*at) || (at != line && (is_digit(at[-1]) || at[-1] == '.'))) {
            continue;
        }
        length = address_length(at);
        if (length > 0u && !is_public_knowledge(at, length)) {
            memset(at, '*', length);
            at += length - 1u;
        }
    }
}

static bool is_private(const support_ini_t *ini, const char *line, size_t name)
{
    size_t i;

    if (_stricmp(ini->section, "multiplayer") != 0) {
        return false;
    }
    for (i = 0; i < sizeof PRIVATE_KEYS / sizeof PRIVATE_KEYS[0]; ++i) {
        size_t length = strlen(PRIVATE_KEYS[i]);
        size_t at;

        for (at = 0; at + length <= name; ++at) {
            if (_strnicmp(line + at, PRIVATE_KEYS[i], length) == 0) {
                return true;
            }
        }
    }
    return false;
}

bool support_text_ini_line(support_ini_t *ini, char *line)
{
    size_t start = strspn(line, " \t");
    char  *equals;

    if (line[start] == '[') {
        size_t length = strcspn(line + start + 1u, "]\r\n");

        if (length >= sizeof ini->section) {
            length = sizeof ini->section - 1u;
        }
        memcpy(ini->section, line + start + 1u, length);
        ini->section[length] = '\0';
        return true;
    }
    equals = strchr(line, '=');
    if (line[start] == ';' || line[start] == '#' || equals == NULL) {
        return false;
    }
    if (is_private(ini, line, (size_t)(equals - line)) &&
        equals[1] != '\0' && equals[1] != '\r' && equals[1] != '\n') {
        memset(equals + 1, '*', strcspn(equals + 1, "\r\n"));
    }
    return true;
}
