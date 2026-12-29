/* update_notice.c: a message box before the game starts, and one question to GitHub behind it.
 *
 * The question is asked on a thread while the game comes up, and its answer is kept in a small file
 * of its own and used at the NEXT start. Waiting for it instead would hold up every start for the
 * sake of the few that have something to say.
 *
 * A box, and not something drawn in the main menu, because the engine's menus take every key and
 * click for themselves: the menu's callback runs before the engine's message hooks and answers
 * "handled" (0x00460A54). The box stands before the engine has made its window, so it needs nothing
 * from the engine.
 *
 * Nothing is downloaded but that one text file, and nothing is ever installed.
 */
#include "update_notice.h"

#include "update_fetch.h"
#include "update_rule.h"

#include "common/host_image.h"
#include "common/ini.h"
#include "common/logging.h"
#include "common/text.h"
#include "common/version.h"

#include <windows.h>
#include <shellapi.h>

#include <stdint.h>
#include <stdlib.h>

#define SECTION      "update_notice"
#define FILE_HOST    L"raw.githubusercontent.com"
#define FILE_PATH    L"/OpenPhantom/OpenPhantom/main/latest_version.txt"

/* What is remembered between two starts. In a file of its own, because a thread of this DLL writes
 * it and the other features are reading engine_fixes.ini meanwhile. */
#define KEPT_FILE    "openphantom_update.ini"
#define KEPT_SECTION "latest"

static char kept_path[MAX_PATH];

static void keep(const char *key, const char *value)
{
    if (!WritePrivateProfileStringA(KEPT_SECTION, key, value, kept_path)) {
        log_warning("%s could not be written to %s (error %lu)", key, KEPT_FILE, GetLastError());
    }
}

static void recall(const char *key, char *out, size_t size)
{
    (void)GetPrivateProfileStringA(KEPT_SECTION, key, "", out, (DWORD)size, kept_path);
}

static uint32_t seconds_now(void)
{
    FILETIME  now;
    ULONGLONG ticks;

    GetSystemTimeAsFileTime(&now);
    ticks = ((ULONGLONG)now.dwHighDateTime << 32) | now.dwLowDateTime;
    return (uint32_t)((ticks - 116444736000000000ULL) / 10000000ULL);   /* since 1970 */
}

static DWORD WINAPI check_thread(LPVOID unused)
{
    static char      body[UPDATE_FETCH_MAX];
    update_release_t release;
    const char      *why = "";
    char             now[16];
    size_t           size = 0;

    (void)unused;
    if (!update_fetch(FILE_HOST, FILE_PATH, body, sizeof body, &size, &why)) {
        log_info("no word about a newer version: %s", why);
        return 0;
    }
    if (!update_release_parse(body, size, &release)) {
        log_warning("the version file could not be read, so nothing is taken from it");
        return 0;
    }
    keep("version", release.version);
    keep("page", release.page);
    keep("news", release.news);
    text_format(now, sizeof now, "%lu", (unsigned long)seconds_now());
    keep("checked", now);
    log_info("the newest version is %s, this is %s", release.version, OPENPHANTOM_VERSION);
    return 0;
}

/* True when the page was opened, and then this start of the game has served its purpose: the
 * installer cannot replace the DLLs of a game that runs. */
static bool open_page(const char *page)
{
    HINSTANCE answer = ShellExecuteA(NULL, "open", page, NULL, NULL, SW_SHOWNORMAL);

    if ((INT_PTR)answer > 32) {
        return true;
    }
    log_warning("the page could not be opened (%ld)", (long)(INT_PTR)answer);
    return false;
}

static void tell(const update_release_t *release)
{
    char text[640];

    text_format(text, sizeof text,
                "OpenPhantom %s is out. You have %s.\n\n%s%s"
                "Open the download page now?\n\n"
                "Yes opens the page and closes the game, so you can update.\n"
                "No starts the game, and you are not asked about %s again.",
                release->version, OPENPHANTOM_VERSION, release->news,
                release->news[0] != '\0' ? "\n\n" : "", release->version);

    if (MessageBoxA(NULL, text, "OpenPhantom",
                    MB_YESNO | MB_ICONINFORMATION | MB_SETFOREGROUND | MB_TOPMOST) != IDYES) {
        keep("declined", release->version);
        log_info("%s was turned down and is not mentioned again", release->version);
        return;
    }
    if (open_page(release->page)) {
        log_info("the download page of %s was opened, the game closes", release->version);
        ExitProcess(0);
    }
    text_format(text, sizeof text,
                "The page could not be opened. This is its address:\n\n%s\n\nThe game starts now.",
                release->page);
    (void)MessageBoxA(NULL, text, "OpenPhantom",
                      MB_OK | MB_ICONINFORMATION | MB_SETFOREGROUND | MB_TOPMOST);
}

void update_notice_install(void)
{
    update_release_t kept;
    char             declined[UPDATE_VERSION_MAX];
    char             checked[16];
    HANDLE           thread;

    log_init(SECTION, false);
    if (!host_image_resolve()) {
        log_error("no 32-bit host image");
        return;
    }
    if (!ini_read_bool(SECTION, "Enabled", true)) {
        log_info("disabled, nothing is asked of the network");
        return;
    }
    if (text_format(kept_path, sizeof kept_path, "%s" KEPT_FILE, host_directory()) >=
        sizeof kept_path - 1u) {
        log_warning("the game folder's path is too long, so nothing is checked");
        return;
    }

    recall("version", kept.version, sizeof kept.version);
    recall("page", kept.page, sizeof kept.page);
    recall("news", kept.news, sizeof kept.news);
    recall("declined", declined, sizeof declined);
    recall("checked", checked, sizeof checked);

    if (update_should_tell(&kept, OPENPHANTOM_VERSION, declined)) {
        tell(&kept);
    }
    if (!update_check_is_due(seconds_now(), (uint32_t)strtoul(checked, NULL, 10))) {
        log_info("asked within the last day, so not asked again");
        return;
    }
    thread = CreateThread(NULL, 0, check_thread, NULL, 0, NULL);
    if (thread == NULL) {
        log_warning("no thread to ask on (error %lu)", GetLastError());
        return;
    }
    (void)CloseHandle(thread);
}
