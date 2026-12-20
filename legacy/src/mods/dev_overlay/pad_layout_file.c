/* pad_layout_file.c: see pad_layout_file.h. */
#include "pad_layout_file.h"

#include "common/text.h"

#include <windows.h>

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define GAME_SECTION "options"
#define ENABLE_KEY   "JOYENABLE"
#define KEPT_MARK    "Kept"

/* The [options] section of a played installation is under four kilobytes. */
#define SECTION_MAX  16384u
#define NAME_MAX_LEN 32u

typedef struct pad_key {
    const char *name;
    uint32_t    value;
} pad_key_t;

/* One number per row of the game's table: the low byte is the part of the pad, the high byte what
 * it does. 1 and 2 turn, 3 and 4 walk, 5 and up are the buttons of the controls screen, and 20 is
 * the game's own "none". A row whose low byte is 0 gives the part named above it a second job.
 * 65535 ends the table. The numbers were read off a played installation, and they come back
 * unchanged after the controls screen has been opened and closed. */
static const pad_key_t PS1_LAYOUT[] = {
    { "X0JOY",   258u }, { "X1JOY",   513u }, { "Y0JOY",   772u }, { "Y1JOY",  1027u },
    { "Z0JOY",   261u }, { "Z1JOY",   518u }, { "R0JOY",   775u }, { "R1JOY",  2560u },
    { "R2JOY",  1032u }, { "R3JOY",  2560u }, { "U0JOY",  5129u }, { "U1JOY",  5130u },
    { "P0JOY",   781u }, { "P1JOY",  1038u }, { "P2JOY",  4623u }, { "P3JOY",  4880u },
    { "K0JOY",  1553u }, { "K1JOY",  2322u }, { "K2JOY",  1299u }, { "K3JOY",  1812u },
    { "K4JOY",  2069u }, { "K5JOY",  2582u }, { "K6JOY",  2071u }, { "K7JOY",   256u },
    { "K8JOY",  2072u }, { "K9JOY",  3097u }, { "K10JOY", 1306u }, { "K11JOY", 1307u },
    { "K12JOY", 3100u }, { "K13JOY", 3357u }, { "K14JOY", 3614u }, { "K15JOY", 3871u },
    { "K16JOY", 4128u }, { "K17JOY", 4385u }, { "K18JOY", 1314u }, { "K19JOY", 1315u },
    { "K20JOY", 1316u }, { "K21JOY",  293u }, { "K22JOY", 2048u }, { "K23JOY",  550u },
    { "K24JOY", 2048u }, { "K25JOY",  807u }, { "K26JOY", 2560u }, { "K27JOY", 1064u },
    { "K28JOY", 2560u }, { "K29JOY",  297u }, { "K30JOY", 1280u }, { "K31JOY",  554u },
    { "K32JOY", 1280u }, { "K33JOY",  811u }, { "K34JOY", 1280u }, { "K35JOY", 1068u },
    { "K36JOY", 1280u }, { "K37JOY", 2605u }, { "K38JOY", 2606u }, { "K39JOY", 2607u },
    { "K40JOY", 2608u }, { "K41JOY", 65535u }, { "K42JOY", 65535u }
};
#define PS1_LAYOUT_COUNT (sizeof PS1_LAYOUT / sizeof PS1_LAYOUT[0])

/* D-pad up as the game writes it for "none". */
#define DPAD_UP_KEY  "P0JOY"
#define DPAD_UP_NONE 5133u

/* The rest of the D-pad as the game's built in layout has it. The game fills a group from that
 * layout only while the group's first key is missing, so a file that carries P0JOY has to carry
 * these three as well, or the other directions are gone. */
static const pad_key_t DPAD_REST[] = {
    { "P1JOY", 1038u }, { "P2JOY", 271u }, { "P3JOY", 528u }
};
#define DPAD_REST_COUNT (sizeof DPAD_REST / sizeof DPAD_REST[0])

/* One [options] section in memory, as the profile API hands it over: `key=value` runs, each ended
 * by a NUL, with a second NUL after the last. */
typedef struct section_text {
    char text[SECTION_MAX];
} section_text_t;

static void section_load(const char *path, const char *section, section_text_t *out)
{
    out->text[0] = '\0';
    out->text[1] = '\0';
    (void)GetPrivateProfileSectionA(section, out->text, (DWORD)sizeof out->text, path);
    out->text[sizeof out->text - 2u] = '\0';
    out->text[sizeof out->text - 1u] = '\0';
}

/* Splits one run into its name and value. False for a line that has no name or one too long to be
 * a binding. */
static bool entry_split(const char *entry, char name[NAME_MAX_LEN], const char **value)
{
    const char *equals = strchr(entry, '=');
    size_t      length;

    if (equals == NULL) {
        return false;
    }
    length = (size_t)(equals - entry);
    while (length > 0u && entry[length - 1u] == ' ') {
        --length;
    }
    if (length == 0u || length >= NAME_MAX_LEN) {
        return false;
    }
    memcpy(name, entry, length);
    name[length] = '\0';
    *value = equals + 1;
    while (**value == ' ') {
        ++*value;
    }
    return true;
}

static const char *section_value(const section_text_t *section, const char *wanted)
{
    const char *entry;

    for (entry = section->text; *entry != '\0'; entry += strlen(entry) + 1u) {
        char        name[NAME_MAX_LEN];
        const char *value;

        if (entry_split(entry, name, &value) && _stricmp(name, wanted) == 0) {
            return value;
        }
    }
    return NULL;
}

/* A binding's name: one of the eight group letters, a number, JOY. */
static bool is_binding(const char *name)
{
    size_t at = 1;

    if (name[0] == '\0' || strchr("XYZRUVPKxyzruvpk", name[0]) == NULL) {
        return false;
    }
    while (name[at] >= '0' && name[at] <= '9') {
        ++at;
    }
    return at > 1u && _stricmp(name + at, "JOY") == 0;
}

static bool is_pad_key(const char *name)
{
    return is_binding(name) || _stricmp(name, ENABLE_KEY) == 0;
}

static bool write_number(const char *path, const char *name, uint32_t value)
{
    char text[16];

    text_format(text, sizeof text, "%u", (unsigned)value);
    return WritePrivateProfileStringA(GAME_SECTION, name, text, path) != 0;
}

static bool layout_names(const char *name)
{
    size_t i;

    for (i = 0; i < PS1_LAYOUT_COUNT; ++i) {
        if (_stricmp(PS1_LAYOUT[i].name, name) == 0) {
            return true;
        }
    }
    return false;
}

/* Removes the bindings of [options] that what is about to be written has no row for, so the game
 * fills those groups itself. `next` is the section to be written, NULL for the layout above. */
static bool remove_others(const char *path, const section_text_t *options,
                          const section_text_t *next)
{
    const char *entry;
    bool        ok = true;

    for (entry = options->text; *entry != '\0'; entry += strlen(entry) + 1u) {
        char        name[NAME_MAX_LEN];
        const char *value;

        if (entry_split(entry, name, &value) && is_binding(name) &&
            !((next == NULL) ? layout_names(name) : section_value(next, name) != NULL)) {
            ok = WritePrivateProfileStringA(GAME_SECTION, name, NULL, path) != 0 && ok;
        }
    }
    return ok;
}

/* Copies every pad key of [options] into the kept section in one write, behind a mark, so a
 * player who had no pad key at all is told apart from one whose keys were never kept. */
static bool keep_own(const char *path, const section_text_t *options)
{
    static section_text_t kept;
    const char           *entry;
    size_t                used;

    text_format(kept.text, sizeof kept.text, "%s=1", KEPT_MARK);
    used = strlen(kept.text) + 1u;
    for (entry = options->text; *entry != '\0'; entry += strlen(entry) + 1u) {
        char        name[NAME_MAX_LEN];
        const char *value;

        if (entry_split(entry, name, &value) && is_pad_key(name)) {
            size_t length = strlen(name) + 1u + strlen(value) + 1u;

            if (used + length + 1u > sizeof kept.text) {
                return false;
            }
            text_format(kept.text + used, sizeof kept.text - used, "%s=%s", name, value);
            used += length;
        }
    }
    kept.text[used] = '\0';
    return WritePrivateProfileSectionA(PAD_LAYOUT_KEPT_SECTION, kept.text, path) != 0;
}

int32_t pad_layout_file_enabled(const char *path)
{
    return (path == NULL) ? 1 : (int32_t)GetPrivateProfileIntA(GAME_SECTION, ENABLE_KEY, 1, path);
}

bool pad_layout_file_is_ps1(const char *path)
{
    static section_text_t options;
    const char           *enabled;
    size_t                i;

    if (path == NULL) {
        return false;
    }
    section_load(path, GAME_SECTION, &options);
    enabled = section_value(&options, ENABLE_KEY);
    if (enabled != NULL && atoi(enabled) == 0) {
        return false;                    /* the pad is switched off, so no layout is in force */
    }
    for (i = 0; i < PS1_LAYOUT_COUNT; ++i) {
        const char   *text = section_value(&options, PS1_LAYOUT[i].name);
        unsigned long value;

        if (text == NULL) {
            return false;
        }
        value = strtoul(text, NULL, 10);
        if (value != PS1_LAYOUT[i].value &&
            !(value == DPAD_UP_NONE && strcmp(PS1_LAYOUT[i].name, DPAD_UP_KEY) == 0)) {
            return false;
        }
    }
    return true;
}

bool pad_layout_file_set_ps1(const char *path, bool wine)
{
    static section_text_t options;
    bool                  ok;
    size_t                i;

    if (path == NULL) {
        return false;
    }
    if (pad_layout_file_is_ps1(path)) {
        return true;
    }
    section_load(path, GAME_SECTION, &options);
    if (!keep_own(path, &options)) {
        return false;                    /* nothing of the player's has been changed yet */
    }

    ok = write_number(path, ENABLE_KEY, 1u);
    for (i = 0; i < PS1_LAYOUT_COUNT; ++i) {
        bool none = wine && strcmp(PS1_LAYOUT[i].name, DPAD_UP_KEY) == 0;

        ok = write_number(path, PS1_LAYOUT[i].name, none ? DPAD_UP_NONE : PS1_LAYOUT[i].value) &&
             ok;
    }
    ok = remove_others(path, &options, NULL) && ok;
    if (!ok) {
        (void)pad_layout_file_set_own(path, wine);     /* half a layout is nobody's */
    }
    return ok;
}

bool pad_layout_file_set_own(const char *path, bool wine)
{
    static section_text_t options;
    static section_text_t kept;
    const char           *entry;
    bool                  ok;
    size_t                i;

    if (path == NULL) {
        return false;
    }
    section_load(path, GAME_SECTION, &options);
    section_load(path, PAD_LAYOUT_KEPT_SECTION, &kept);

    /* With nothing kept the section is empty, so every binding goes and nothing is written. */
    ok = remove_others(path, &options, &kept);
    if (section_value(&kept, KEPT_MARK) != NULL) {
        for (entry = kept.text; *entry != '\0'; entry += strlen(entry) + 1u) {
            char        name[NAME_MAX_LEN];
            const char *value;

            if (entry_split(entry, name, &value) && is_pad_key(name)) {
                ok = WritePrivateProfileStringA(GAME_SECTION, name, value, path) != 0 && ok;
            }
        }
        if (section_value(&kept, ENABLE_KEY) == NULL) {
            ok = WritePrivateProfileStringA(GAME_SECTION, ENABLE_KEY, NULL, path) != 0 && ok;
        }
    }

    /* The D-pad's rows of the built in layout, with up left out, for a file that has none of its
     * own under Wine. */
    if (wine && GetPrivateProfileIntA(GAME_SECTION, DPAD_UP_KEY, 0, path) == 0) {
        ok = write_number(path, DPAD_UP_KEY, DPAD_UP_NONE) && ok;
        for (i = 0; i < DPAD_REST_COUNT; ++i) {
            ok = write_number(path, DPAD_REST[i].name, DPAD_REST[i].value) && ok;
        }
    }

    /* Dropped last, so a write refused half way leaves the player's bindings kept. */
    if (ok && section_value(&kept, KEPT_MARK) != NULL) {
        ok = WritePrivateProfileStringA(PAD_LAYOUT_KEPT_SECTION, NULL, NULL, path) != 0;
    }
    return ok;
}
