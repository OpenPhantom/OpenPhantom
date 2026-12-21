/* controls_save_row.c: see controls_save_row.h. */
#include "controls_save_row.h"

#include "controls_file.h"
#include "pad_layout_file.h"
#include "pad_layout_live.h"

#include "common/host_image.h"
#include "common/ini.h"
#include "common/logging.h"
#include "common/platform.h"
#include "common/text.h"

#include <windows.h>

typedef enum last_press {
    LAST_NONE = 0,
    LAST_SAVED,
    LAST_LOADED_NOW,
    LAST_LOADED_ON_RESTART,
    LAST_MISSING,
    LAST_NOT_CONTROLS,
    LAST_FAILED
} last_press_t;

/* Indented like every note that belongs to the rows above it, and each one short enough for the
 * panel's narrowest width. */
static const char *const LAST_WORDS[] = {
    "    File: " CONTROLS_FILE_NAME " in the game folder",
    "    Saved: " CONTROLS_FILE_NAME " in the game folder",
    "    Loaded, in force now",
    "    Loaded, takes effect after a restart",
    "    No " CONTROLS_FILE_NAME " in the game folder",
    "    That file is not one this menu saved",
    "    Could not write; see engine_fixes.log"
};
_Static_assert(sizeof LAST_WORDS / sizeof LAST_WORDS[0] == (size_t)LAST_FAILED + 1u,
               "a sentence for every outcome");

static struct {
    char         game[MAX_PATH];
    char         saved[MAX_PATH];
    last_press_t last;
} state;

/* The three files, next to the game. False when a path did not fit. */
static bool paths_of(controls_paths_t *out)
{
    if (state.game[0] == '\0') {
        if (text_format(state.game, sizeof state.game, "%sobi.ini", host_directory()) >=
                sizeof state.game - 1u ||
            text_format(state.saved, sizeof state.saved, "%s" CONTROLS_FILE_NAME,
                        host_directory()) >= sizeof state.saved - 1u) {
            state.game[0] = '\0';
            return false;
        }
    }
    out->game  = state.game;
    out->patch = ini_path();
    out->saved = state.saved;
    return true;
}

bool controls_save_row_save(void)
{
    controls_paths_t paths;

    if (!paths_of(&paths) || controls_file_save(&paths) != CONTROLS_FILE_OK) {
        log_warning("the controls could not be saved to %s", state.saved);
        state.last = LAST_FAILED;
        return false;
    }
    log_info("the controls were saved to %s", state.saved);
    state.last = LAST_SAVED;
    return true;
}

bool controls_save_row_load(void)
{
    controls_paths_t       paths;
    controls_file_result_t result;

    if (!paths_of(&paths)) {
        state.last = LAST_FAILED;
        return false;
    }
    result = controls_file_load(&paths, platform_is_wine());
    switch (result) {
    case CONTROLS_FILE_OK:
        break;
    case CONTROLS_FILE_MISSING:
        state.last = LAST_MISSING;
        return false;
    case CONTROLS_FILE_NOT_CONTROLS:
        log_warning("%s is not a file of saved controls, so nothing was loaded", state.saved);
        state.last = LAST_NOT_CONTROLS;
        return false;
    case CONTROLS_FILE_WRITE_FAILED:
    default:
        log_warning("the controls in %s could not all be written to the game's files",
                    state.saved);
        state.last = LAST_FAILED;
        return false;
    }
    state.last = pad_layout_live_apply(pad_layout_file_enabled(state.game))
                     ? LAST_LOADED_NOW
                     : LAST_LOADED_ON_RESTART;
    log_info("the controls were loaded from %s, %s", state.saved,
             (state.last == LAST_LOADED_NOW) ? "in force now" : "in force on the next start");
    return true;
}

void controls_save_row_note(char *out, size_t size, bool *warn)
{
    if (warn != NULL) {
        *warn = state.last >= LAST_MISSING;
    }
    if (out != NULL && size > 0u) {
        text_format(out, size, "%s", LAST_WORDS[state.last]);
    }
}
