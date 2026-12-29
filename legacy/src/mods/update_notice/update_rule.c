/* update_rule.c: see update_rule.h. */
#include "update_rule.h"

#include <string.h>

#define NUMBERS_IN_A_VERSION 3u
#define DIGITS_MAX           3u

static bool is_digit(char c)
{
    return c >= '0' && c <= '9';
}

/* Reads the three numbers at the head of `text`. Answers where they end, or NULL. */
static const char *read_version(const char *text, uint32_t numbers[NUMBERS_IN_A_VERSION])
{
    size_t i;

    if (text == NULL) {
        return NULL;
    }
    for (i = 0; i < NUMBERS_IN_A_VERSION; ++i) {
        size_t digits = 0;

        if (i > 0u) {
            if (*text != '.') {
                return NULL;
            }
            ++text;
        }
        numbers[i] = 0;
        while (is_digit(*text)) {
            if (++digits > DIGITS_MAX) {
                return NULL;
            }
            numbers[i] = numbers[i] * 10u + (uint32_t)(*text - '0');
            ++text;
        }
        if (digits == 0u) {
            return NULL;
        }
    }
    return text;
}

bool update_version_is_good(const char *version)
{
    uint32_t    numbers[NUMBERS_IN_A_VERSION];
    const char *end = read_version(version, numbers);

    return end != NULL && *end == '\0' && (size_t)(end - version) < UPDATE_VERSION_MAX;
}

bool update_page_is_good(const char *page)
{
    static const char ROOT[] = UPDATE_PAGE_ROOT;
    const char       *c;

    if (page == NULL || strlen(page) >= UPDATE_PAGE_MAX ||
        strncmp(page, ROOT, sizeof ROOT - 1u) != 0) {
        return false;
    }
    for (c = page + sizeof ROOT - 1u; *c != '\0'; ++c) {
        if (!is_digit(*c) && !(*c >= 'a' && *c <= 'z') && !(*c >= 'A' && *c <= 'Z') &&
            strchr("._-/", *c) == NULL) {
            return false;
        }
        /* Two dots are a step up, and a step up leaves the root. */
        if (c[0] == '.' && c[1] == '.') {
            return false;
        }
    }
    return true;
}

bool update_news_is_good(const char *news)
{
    const char *c;

    if (news == NULL || strlen(news) >= UPDATE_NEWS_MAX) {
        return false;
    }
    for (c = news; *c != '\0'; ++c) {
        if (*c < 0x20 || *c > 0x7E) {
            return false;
        }
    }
    return true;
}

/* Copies the rest of a line that begins with `key`. A value that does not fit clears `fits`, which
 * refuses the whole file. */
static void take_value(const char *line, size_t length, const char *key, char *out, size_t size,
                       bool *fits)
{
    const size_t skip = strlen(key);

    if (length < skip || strncmp(line, key, skip) != 0) {
        return;
    }
    line += skip;
    length -= skip;
    while (length > 0u && (line[length - 1u] == '\r' || line[length - 1u] == ' ')) {
        --length;
    }
    if (length >= size || memchr(line, '\0', length) != NULL) {
        *fits = false;
        return;
    }
    memcpy(out, line, length);
    out[length] = '\0';
}

bool update_release_parse(const char *text, size_t size, update_release_t *out)
{
    update_release_t found;
    bool             fits = true;
    size_t           at = 0;

    if (text == NULL || out == NULL) {
        return false;
    }
    memset(&found, 0, sizeof found);
    while (at < size) {
        const char *line = text + at;
        const char *end  = (const char *)memchr(line, '\n', size - at);
        size_t      length = end != NULL ? (size_t)(end - line) : size - at;

        take_value(line, length, "version=", found.version, sizeof found.version, &fits);
        take_value(line, length, "page=", found.page, sizeof found.page, &fits);
        take_value(line, length, "news=", found.news, sizeof found.news, &fits);
        at += length + 1u;
    }
    if (!fits || !update_version_is_good(found.version) || !update_page_is_good(found.page) ||
        !update_news_is_good(found.news)) {
        return false;
    }
    *out = found;
    return true;
}

bool update_version_is_newer(const char *candidate, const char *installed)
{
    uint32_t    theirs[NUMBERS_IN_A_VERSION];
    uint32_t    ours[NUMBERS_IN_A_VERSION];
    const char *end;
    size_t      i;

    end = read_version(installed, ours);
    if (!update_version_is_good(candidate) || read_version(candidate, theirs) == NULL ||
        end == NULL || (*end != '\0' && *end != ' ')) {
        return false;
    }
    for (i = 0; i < NUMBERS_IN_A_VERSION; ++i) {
        if (theirs[i] != ours[i]) {
            return theirs[i] > ours[i];
        }
    }
    return false;
}

bool update_should_tell(const update_release_t *release, const char *installed,
                        const char *declined)
{
    if (release == NULL || !update_page_is_good(release->page) ||
        !update_news_is_good(release->news) ||
        !update_version_is_newer(release->version, installed)) {
        return false;
    }
    return declined == NULL || strcmp(declined, release->version) != 0;
}

bool update_check_is_due(uint32_t now, uint32_t last)
{
    return last == 0u || now < last || now - last >= UPDATE_CHECK_EVERY_S;
}
