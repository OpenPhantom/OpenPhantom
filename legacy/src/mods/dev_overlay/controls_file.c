/* controls_file.c: see controls_file.h. */
#include "controls_file.h"

#include "pad_layout_file.h"
#include "profile_section.h"

#include "common/text.h"

#include <windows.h>

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define GAME_SECTION   "options"
#define HEADER_SECTION "openphantom_controls"
#define VERSION_KEY    "Version"
#define FILE_VERSION   1
#define KEYS_SECTION   "keyboard"
#define PAD_SECTION    "pad"

/* The game's keyboard table has this many rows. */
#define KEY_ROWS 124

/* The whole saved file is written from one buffer. A played obi.ini's bindings and the settings
 * below come to about two kilobytes. */
#define FILE_TEXT_MAX 32768u
#define VALUE_MAX     128u

typedef struct kept_setting {
    const char *section;
    const char *key;
} kept_setting_t;

/* This patch's control settings. The installer carries the same list over an update, in
 * KeptControlSettings of openphantom_installer.iss, and the two change together. */
static const kept_setting_t KEPT_SETTINGS[] = {
    { "enhanced_input", "MouseLook" },          { "enhanced_input", "MouseDegreesPerCount" },
    { "enhanced_input", "Strafe" },             { "enhanced_input", "StrafeInvert" },
    { "enhanced_input", "FreeLook" },           { "enhanced_input", "CameraFollow" },
    { "enhanced_input", "AirControl" },         { "enhanced_input", "PadStick" },
    { "enhanced_input", "OriginalMovementKey" },
    { "enhanced_input", "OriginalMovementButton" },
    { "enhanced_input", "PadControllerIndex" }, { "enhanced_input", "PadDeadzone" },
    { "enhanced_input", "PadRunThreshold" },    { "enhanced_input", "PadEngineRightStick" },
    { "enhanced_input", "TurnFasterRunning" },  { "enhanced_input", "RunTurnScale" },
    { "controller_input", "Rumble" },           { "controller_input", "RumbleStrength" },
    { "controller_input", "Enabled" },          { "controller_input", "LookEnabled" },
    { "controller_input", "LookVertical" },     { "controller_input", "PauseEnabled" },
    { "controller_input", "RollEnabled" },      { "controller_input", "ControllerIndex" },
    { "controller_input", "Deadzone" },         { "controller_input", "LookSensitivity" },
    { "controller_input", "TriggerThreshold" }, { "dev_overlay", "OpenKey" },
    { "dev_overlay", "SpawnPlaceKey" },         { "dev_overlay", "SpawnFaceKey" },
    { "dev_overlay", "PadEnabled" },            { "dev_overlay", "PadOpenButtons" },
    { "dev_overlay", "PadDeadzone" },           { "dev_overlay", "PadPointerSpeed" },
    { "dev_overlay", "PadLookSpeed" },          { "gameplay", "QuickLoadKey" },
    { "multiplayer", "ChatKey" },               { "multiplayer", "ScoreboardKey" }
};
#define KEPT_SETTING_COUNT (sizeof KEPT_SETTINGS / sizeof KEPT_SETTINGS[0])

/* What a player opening the file in a text editor reads first. */
static const char FILE_INTRO[] =
    "; OpenPhantom controls, saved from the dev menu (F6, Controls).\r\n"
    "; Your keyboard and pad buttons and the patch's control settings.\r\n"
    "; Keep a copy anywhere you like. To load it, put it in the game folder\r\n"
    "; as " CONTROLS_FILE_NAME " and press \"Load my controls from the file\".\r\n";

/* A keyboard binding's name: a row number of the table, then KEY. */
static bool is_key_binding(const char *name)
{
    size_t at = 0;

    while (name[at] >= '0' && name[at] <= '9') {
        ++at;
    }
    return at > 0u && at <= 3u && _stricmp(name + at, "KEY") == 0 && atoi(name) < KEY_ROWS;
}

/* A binding's value as the game writes it: a number from 0 to 65535 and nothing after it. */
static bool is_binding_value(const char *value)
{
    char         *end = NULL;
    unsigned long number;

    if (*value < '0' || *value > '9') {
        return false;
    }
    number = strtoul(value, &end, 10);
    return end != NULL && *end == '\0' && number <= 65535ul;
}

/* --- the buffer the saved file is built in ----------------------------------------------- */

typedef struct file_text {
    char   text[FILE_TEXT_MAX];
    size_t used;
    bool   full;
} file_text_t;

static void append(file_text_t *out, const char *a, const char *b, const char *c)
{
    size_t length = strlen(a) + strlen(b) + strlen(c);

    if (out->full || out->used + length + 1u > sizeof out->text) {
        out->full = true;
        return;
    }
    text_format(out->text + out->used, sizeof out->text - out->used, "%s%s%s", a, b, c);
    out->used += length;
}

/* Every entry of `options` that `wanted` accepts, under a heading of its own. */
static void append_bindings(file_text_t *out, const char *heading, const profile_section_t *options,
                            bool (*wanted)(const char *name))
{
    const char *entry;

    append(out, "\r\n[", heading, "]\r\n");
    PROFILE_FOR_EACH(entry, options) {
        char        name[PROFILE_NAME_MAX_LEN];
        const char *value;

        if (profile_entry_split(entry, name, &value) && wanted(name) && is_binding_value(value)) {
            append(out, name, "=", value);
            append(out, "\r\n", "", "");
        }
    }
}

static void append_settings(file_text_t *out, const char *patch)
{
    const char *open_section = NULL;
    size_t      i;

    for (i = 0; i < KEPT_SETTING_COUNT; ++i) {
        char value[VALUE_MAX];

        if (GetPrivateProfileStringA(KEPT_SETTINGS[i].section, KEPT_SETTINGS[i].key, "", value,
                                     (DWORD)sizeof value, patch) == 0u) {
            continue;                    /* not in the player's file, so nothing to carry */
        }
        if (open_section == NULL || strcmp(open_section, KEPT_SETTINGS[i].section) != 0) {
            append(out, "\r\n[", KEPT_SETTINGS[i].section, "]\r\n");
            open_section = KEPT_SETTINGS[i].section;
        }
        append(out, KEPT_SETTINGS[i].key, "=", value);
        append(out, "\r\n", "", "");
    }
}

/* Writes a file beside the target and moves it over the target, so the old file stays whole until
 * the new one is. */
static bool write_whole(const char *path, const char *text, size_t length)
{
    char   temporary[MAX_PATH];
    HANDLE file;
    DWORD  written = 0;
    bool   ok;

    if (text_format(temporary, sizeof temporary, "%s.new", path) >= sizeof temporary - 1u) {
        return false;
    }
    file = CreateFileA(temporary, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL,
                       NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }
    ok = WriteFile(file, text, (DWORD)length, &written, NULL) && written == (DWORD)length &&
         FlushFileBuffers(file);
    CloseHandle(file);
    ok = ok && MoveFileExA(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    if (!ok) {
        (void)DeleteFileA(temporary);
    }
    return ok;
}

controls_file_result_t controls_file_save(const controls_paths_t *paths)
{
    static profile_section_t options;
    static file_text_t       out;
    char                     version[8];

    if (paths == NULL || paths->game == NULL || paths->patch == NULL || paths->saved == NULL) {
        return CONTROLS_FILE_WRITE_FAILED;
    }
    profile_section_load(paths->game, GAME_SECTION, &options);

    out.used = 0;
    out.full = false;
    out.text[0] = '\0';
    text_format(version, sizeof version, "%d", FILE_VERSION);
    append(&out, FILE_INTRO, "", "");
    append(&out, "\r\n[" HEADER_SECTION "]\r\n", VERSION_KEY "=", version);
    append(&out, "\r\n", "", "");
    append_bindings(&out, KEYS_SECTION, &options, is_key_binding);
    append_bindings(&out, PAD_SECTION, &options, pad_layout_file_is_pad_key);
    append_settings(&out, paths->patch);

    if (out.full || !write_whole(paths->saved, out.text, out.used)) {
        return CONTROLS_FILE_WRITE_FAILED;
    }
    return CONTROLS_FILE_OK;
}

/* --- loading --------------------------------------------------------------------------- */

/* A binding of obi.ini that belongs to the part being replaced, keyboard or pad. */
static bool is_replaced(const char *name)
{
    return is_key_binding(name) || pad_layout_file_is_pad_key(name);
}

static bool write_bindings(const char *game, const profile_section_t *saved,
                           bool (*wanted)(const char *name))
{
    const char *entry;
    bool        ok = true;

    PROFILE_FOR_EACH(entry, saved) {
        char        name[PROFILE_NAME_MAX_LEN];
        const char *value;

        if (profile_entry_split(entry, name, &value) && wanted(name) && is_binding_value(value)) {
            ok = WritePrivateProfileStringA(GAME_SECTION, name, value, game) != 0 && ok;
        }
    }
    return ok;
}

/* Removes every binding of obi.ini the saved file does not carry, or carries with a value that is
 * not a binding, so the game fills those rows itself, as it did when the file was saved. */
static bool remove_unsaved(const char *game, const profile_section_t *options,
                           const profile_section_t *keys, const profile_section_t *pad)
{
    const char *entry;
    bool        ok = true;

    PROFILE_FOR_EACH(entry, options) {
        char        name[PROFILE_NAME_MAX_LEN];
        const char *value;
        const char *saved;

        if (!profile_entry_split(entry, name, &value) || !is_replaced(name)) {
            continue;
        }
        saved = profile_section_value(is_key_binding(name) ? keys : pad, name);
        if (saved == NULL || !is_binding_value(saved)) {
            ok = WritePrivateProfileStringA(GAME_SECTION, name, NULL, game) != 0 && ok;
        }
    }
    return ok;
}

static bool load_settings(const char *saved, const char *patch)
{
    bool   ok = true;
    size_t i;

    for (i = 0; i < KEPT_SETTING_COUNT; ++i) {
        char value[VALUE_MAX];

        if (GetPrivateProfileStringA(KEPT_SETTINGS[i].section, KEPT_SETTINGS[i].key, "", value,
                                     (DWORD)sizeof value, saved) == 0u) {
            continue;                    /* the file does not carry it, so it stays as it is */
        }
        ok = WritePrivateProfileStringA(KEPT_SETTINGS[i].section, KEPT_SETTINGS[i].key, value,
                                        patch) != 0 &&
             ok;
    }
    return ok;
}

controls_file_result_t controls_file_load(const controls_paths_t *paths)
{
    static profile_section_t options;
    static profile_section_t keys;
    static profile_section_t pad;
    static profile_section_t kept;
    bool                     ok;

    if (paths == NULL || paths->game == NULL || paths->patch == NULL || paths->saved == NULL) {
        return CONTROLS_FILE_WRITE_FAILED;
    }
    if (GetFileAttributesA(paths->saved) == INVALID_FILE_ATTRIBUTES) {
        return CONTROLS_FILE_MISSING;
    }
    if (GetPrivateProfileIntA(HEADER_SECTION, VERSION_KEY, 0, paths->saved) != FILE_VERSION) {
        return CONTROLS_FILE_NOT_CONTROLS;   /* nothing has been touched */
    }
    profile_section_load(paths->game, GAME_SECTION, &options);
    profile_section_load(paths->saved, KEYS_SECTION, &keys);
    profile_section_load(paths->saved, PAD_SECTION, &pad);

    ok = remove_unsaved(paths->game, &options, &keys, &pad);
    ok = write_bindings(paths->game, &keys, is_key_binding) && ok;
    ok = write_bindings(paths->game, &pad, pad_layout_file_is_pad_key) && ok;
    /* Bindings kept aside by the PlayStation layout belong to the layout that was in force. When
     * the loaded one is not that layout, the loaded one is the player's own now, and switching the
     * layout off later must not bring the older set back over it. */
    profile_section_load(paths->game, PAD_LAYOUT_KEPT_SECTION, &kept);
    if (kept.text[0] != '\0' && !pad_layout_file_is_ps1(paths->game)) {
        ok = WritePrivateProfileStringA(PAD_LAYOUT_KEPT_SECTION, NULL, NULL, paths->game) != 0 &&
             ok;
    }
    ok = load_settings(paths->saved, paths->patch) && ok;
    return ok ? CONTROLS_FILE_OK : CONTROLS_FILE_WRITE_FAILED;
}
