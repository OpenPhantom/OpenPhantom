/* update_fetch.c: see update_fetch.h. */
#include "update_fetch.h"

#include <windows.h>
#include <winhttp.h>

#define RESOLVE_MS 5000
#define CONNECT_MS 5000
#define SEND_MS    5000
#define RECEIVE_MS 8000

typedef struct connection {
    HINTERNET session;
    HINTERNET host;
    HINTERNET request;
} connection_t;

static void hang_up(connection_t *c)
{
    if (c->request != NULL) {
        (void)WinHttpCloseHandle(c->request);
    }
    if (c->host != NULL) {
        (void)WinHttpCloseHandle(c->host);
    }
    if (c->session != NULL) {
        (void)WinHttpCloseHandle(c->session);
    }
}

/* The user agent names the program and not its version, which the question does not need. */
static bool ask(connection_t *c, const wchar_t *host, const wchar_t *path)
{
    DWORD never = WINHTTP_DISABLE_COOKIES;

    c->session = WinHttpOpen(L"OpenPhantom", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                             WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (c->session == NULL ||
        !WinHttpSetTimeouts(c->session, RESOLVE_MS, CONNECT_MS, SEND_MS, RECEIVE_MS)) {
        return false;
    }
    c->host = WinHttpConnect(c->session, host, INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (c->host == NULL) {
        return false;
    }
    c->request = WinHttpOpenRequest(c->host, L"GET", path, NULL, WINHTTP_NO_REFERER,
                                    WINHTTP_DEFAULT_ACCEPT_TYPES,
                                    WINHTTP_FLAG_SECURE | WINHTTP_FLAG_REFRESH);
    return c->request != NULL &&
           WinHttpSetOption(c->request, WINHTTP_OPTION_DISABLE_FEATURE, &never, sizeof never) &&
           WinHttpSendRequest(c->request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                              WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
           WinHttpReceiveResponse(c->request, NULL);
}

static bool answered_ok(HINTERNET request)
{
    DWORD status = 0;
    DWORD size   = sizeof status;

    return WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                               WINHTTP_HEADER_NAME_BY_INDEX, &status, &size,
                               WINHTTP_NO_HEADER_INDEX) && status == HTTP_STATUS_OK;
}

bool update_fetch(const wchar_t *host, const wchar_t *path, char *out, size_t size,
                  size_t *out_size, const char **out_why)
{
    connection_t c = { NULL, NULL, NULL };
    size_t       have = 0;
    bool         good = false;

    *out_size = 0;
    if (!ask(&c, host, path)) {
        *out_why = "no answer from the network";
    } else if (!answered_ok(c.request)) {
        *out_why = "the file is not there";
    } else {
        *out_why = "the answer broke off or is too long";
        while (have < size) {
            DWORD got = 0;

            if (!WinHttpReadData(c.request, out + have, (DWORD)(size - have), &got)) {
                break;
            }
            if (got == 0u) {
                good = true;
                break;
            }
            have += got;
        }
    }
    hang_up(&c);
    if (good) {
        *out_size = have;
    }
    return good;
}
