/* support_file.c: see support_file.h. */
#include "support_file.h"

#include "support_text.h"

#include "common/host_image.h"
#include "common/logging.h"
#include "common/platform.h"
#include "common/text.h"
#include "common/version.h"

#include <windows.h>

#include <share.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* A line longer than this is sent in pieces. The longest the patch logs is about a kilobyte. */
#define LINE_MAX_LEN 4096u

/* The log grows for as long as the game runs. Its start says what the machine is and its end what
 * went wrong, so a long one is sent as those two parts. */
#define LOG_HEAD_BYTES 400000l
#define LOG_TAIL_BYTES 1600000l

typedef enum last_press { LAST_NONE = 0, LAST_MADE, LAST_FAILED } last_press_t;

static last_press_t last;

typedef LONG (WINAPI *rtl_get_version_t)(OSVERSIONINFOW *);

/* GetVersionEx answers what a compatibility setting tells it to; this one does not. */
static void write_system(FILE *out)
{
    OSVERSIONINFOW    version = { 0 };
    DISPLAY_DEVICEA   card = { 0 };
    DEVMODEA          mode = { 0 };
    HMODULE           ntdll = GetModuleHandleA("ntdll.dll");
    rtl_get_version_t get_version =
        (ntdll != NULL) ? (rtl_get_version_t)(uintptr_t)GetProcAddress(ntdll, "RtlGetVersion")
                        : NULL;
    SYSTEMTIME        now;

    version.dwOSVersionInfoSize = sizeof version;
    if (get_version != NULL) {
        (void)get_version(&version);
    }
    GetLocalTime(&now);
    fprintf(out, "Made:       %04u-%02u-%02u %02u:%02u\r\n", now.wYear, now.wMonth, now.wDay,
            now.wHour, now.wMinute);
    fprintf(out, "Patch:      %s\r\n", OPENPHANTOM_VERSION);
    fprintf(out, "Windows:    %lu.%lu build %lu%s\r\n", version.dwMajorVersion,
            version.dwMinorVersion, version.dwBuildNumber,
            platform_is_wine() ? ", as Wine or Proton reports it" : "");
    card.cb = sizeof card;
    if (EnumDisplayDevicesA(NULL, 0, &card, 0)) {
        fprintf(out, "Graphics:   %s\r\n", card.DeviceString);
    }
    mode.dmSize = sizeof mode;                  /* the screen's own size, whatever its scaling */
    if (EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &mode)) {
        fprintf(out, "Screen:     %lu x %lu, %lu Hz\r\n", mode.dmPelsWidth, mode.dmPelsHeight,
                mode.dmDisplayFrequency);
    }
}

static void write_heading(FILE *out, const char *name)
{
    fprintf(out, "\r\n==================== %s ====================\r\n", name);
}

/* The files directly in one folder that match, with their size and day. */
static void write_listing(FILE *out, const char *folder, const char *pattern)
{
    char             path[MAX_PATH];
    WIN32_FIND_DATAA found;
    HANDLE           search;

    if (text_format(path, sizeof path, "%s%s%s", host_directory(), folder, pattern) >=
        sizeof path - 1u) {
        return;
    }
    search = FindFirstFileA(path, &found);
    if (search == INVALID_HANDLE_VALUE) {
        return;
    }
    do {
        SYSTEMTIME day = { 0 };

        if ((found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0u) {
            continue;
        }
        (void)FileTimeToSystemTime(&found.ftLastWriteTime, &day);
        fprintf(out, "%10lu  %04u-%02u-%02u  %s%s\r\n", found.nFileSizeLow, day.wYear,
                day.wMonth, day.wDay, folder, found.cFileName);
    } while (FindNextFileA(search, &found));
    FindClose(search);
}

/* A file of the game folder opened for reading while the patch still has it open for writing. */
static FILE *open_beside(const char *name)
{
    char path[MAX_PATH];

    if (text_format(path, sizeof path, "%s%s", host_directory(), name) >= sizeof path - 1u) {
        return NULL;
    }
    return _fsopen(path, "rb", _SH_DENYNO);
}

static void write_settings(FILE *out, const char *name)
{
    static char   line[LINE_MAX_LEN];
    support_ini_t ini = { { 0 } };
    FILE         *in = open_beside(name);

    write_heading(out, name);
    if (in == NULL) {
        fprintf(out, "(not there)\r\n");
        return;
    }
    while (fgets(line, (int)sizeof line, in) != NULL) {
        if (support_text_ini_line(&ini, line)) {
            support_text_redact(line);
            fputs(line, out);
        }
    }
    fclose(in);
}

static void write_log(FILE *out, const char *name)
{
    static char line[LINE_MAX_LEN];
    FILE       *in = open_beside(name);
    long        size;
    bool        skipped = false;

    write_heading(out, name);
    if (in == NULL) {
        fprintf(out, "(not there)\r\n");
        return;
    }
    (void)fseek(in, 0, SEEK_END);
    size = ftell(in);
    (void)fseek(in, 0, SEEK_SET);
    while (fgets(line, (int)sizeof line, in) != NULL) {
        if (!skipped && size > LOG_HEAD_BYTES + LOG_TAIL_BYTES && ftell(in) > LOG_HEAD_BYTES) {
            skipped = true;
            fprintf(out, "\r\n(%ld bytes left out here)\r\n\r\n",
                    size - LOG_TAIL_BYTES - ftell(in));
            (void)fseek(in, size - LOG_TAIL_BYTES, SEEK_SET);
            (void)fgets(line, (int)sizeof line, in);      /* the rest of a line cut in two */
            continue;
        }
        support_text_redact(line);
        fputs(line, out);
    }
    fclose(in);
}

static void write_all(FILE *out)
{
    fprintf(out,
            "OpenPhantom support file\r\n"
            "Made from the dev menu, to send along when you report a problem.\r\n"
            "Your Windows user name, internet addresses and multiplayer name are\r\n"
            "blanked out. After a multiplayer session the log can still show the\r\n"
            "names of the players in it.\r\n\r\n");
    write_system(out);
    write_heading(out, "files");
    write_listing(out, "", "*.exe");
    write_listing(out, "", "*.dll");
    write_listing(out, "", "*.lab");
    write_listing(out, "", "*.ini");
    write_listing(out, "mods\\", "*.dll");
    write_settings(out, "engine_fixes.ini");
    write_settings(out, "obi.ini");
    write_settings(out, "dxwrapper.ini");
    write_log(out, "engine_fixes.log");
    write_log(out, "engine_fixes.prev.log");
}

bool support_file_make(void)
{
    char  path[MAX_PATH];
    char  fresh[MAX_PATH];
    FILE *out;
    bool  good;

    last = LAST_FAILED;
    if (text_format(path, sizeof path, "%s" SUPPORT_FILE_NAME, host_directory()) >=
            sizeof path - 1u ||
        text_format(fresh, sizeof fresh, "%s.new", path) >= sizeof fresh - 1u) {
        log_warning("the support file was not made: the game folder's path is too long");
        return false;
    }
    log_info("making the support file");       /* so it stands in the log that goes into it */
    out = _fsopen(fresh, "wb", _SH_DENYWR);
    if (out == NULL) {
        log_warning("the support file could not be created in the game folder");
        return false;
    }
    write_all(out);
    good = ferror(out) == 0;
    good = (fclose(out) == 0) && good;
    if (!good || !MoveFileExA(fresh, path, MOVEFILE_REPLACE_EXISTING)) {
        log_warning("the support file could not be written (error %lu)", GetLastError());
        (void)DeleteFileA(fresh);
        return false;
    }
    last = LAST_MADE;
    return true;
}

void support_file_note(char *out, size_t size, bool *warn)
{
    static const char *const WORDS[] = {
        "    One file with your log and settings",
        "    Made: " SUPPORT_FILE_NAME,
        "    Could not write; see engine_fixes.log"
    };

    if (warn != NULL) {
        *warn = last == LAST_FAILED;
    }
    if (out != NULL && size > 0u) {
        text_format(out, size, "%s", WORDS[last]);
    }
}
