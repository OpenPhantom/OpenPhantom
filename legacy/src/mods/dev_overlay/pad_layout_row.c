/* pad_layout_row.c: see pad_layout_row.h. */
#include "pad_layout_row.h"

#include "pad_layout_file.h"
#include "pad_layout_live.h"

#include "common/host_image.h"
#include "common/logging.h"
#include "common/platform.h"
#include "common/text.h"

#include <windows.h>

#include <stdint.h>

/* The panel builds its rows every frame, and the answer is sixty keys of a file. The file's write
 * time is asked for at most this often, and the keys are read again only when it has moved. */
#define RECHECK_MS 250u

static struct {
    char     path[MAX_PATH];
    FILETIME written;
    DWORD    checked_ms;
    bool     checked;
    bool     on;
    bool     pending;                    /* written, and not yet in force */
} row;

static const char *game_settings_path(void)
{
    if (row.path[0] == '\0' &&
        text_format(row.path, sizeof row.path, "%sobi.ini", host_directory()) >=
            sizeof row.path - 1u) {
        row.path[0] = '\0';
        return NULL;                     /* a path that did not fit is not a path */
    }
    return row.path;
}

bool pad_layout_row_get(void)
{
    WIN32_FILE_ATTRIBUTE_DATA data;
    const char               *path = game_settings_path();
    DWORD                     now  = GetTickCount();

    if (path == NULL) {
        return false;
    }
    if (row.checked && (uint32_t)(now - row.checked_ms) < RECHECK_MS) {
        return row.on;
    }
    row.checked_ms = now;
    if (!GetFileAttributesExA(path, GetFileExInfoStandard, &data)) {
        row.checked = false;
        row.on      = false;
        return false;
    }
    if (!row.checked || CompareFileTime(&data.ftLastWriteTime, &row.written) != 0) {
        row.written = data.ftLastWriteTime;
        row.on      = pad_layout_file_is_ps1(path);
        row.checked = true;
    }
    return row.on;
}

bool pad_layout_row_set(bool enabled)
{
    const char *path = game_settings_path();
    bool        written;
    bool        applied;

    if (path == NULL) {
        return false;
    }
    written = enabled ? pad_layout_file_set_ps1(path, platform_is_wine())
                      : pad_layout_file_set_own(path, platform_is_wine());
    row.checked = false;                 /* the next reading comes from the file */
    if (!written) {
        log_warning("the controller layout could not be written to %s", path);
        return false;
    }
    applied     = pad_layout_live_apply(pad_layout_file_enabled(path));
    row.pending = !applied;
    log_info("controller layout: %s, %s",
             enabled ? "the PlayStation one, with the player's own bindings kept aside"
                     : "the player's own bindings again",
             applied ? "in force now" : "in force on the next start");
    return true;
}

bool pad_layout_row_waits_for_restart(void)
{
    return row.pending || !pad_layout_live_available();
}
