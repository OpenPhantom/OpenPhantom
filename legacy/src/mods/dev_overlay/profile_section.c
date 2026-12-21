/* profile_section.c: see profile_section.h. */
#include "profile_section.h"

#include <windows.h>

#include <string.h>

void profile_section_load(const char *path, const char *section, profile_section_t *out)
{
    out->text[0] = '\0';
    out->text[1] = '\0';
    (void)GetPrivateProfileSectionA(section, out->text, (DWORD)sizeof out->text, path);
    out->text[sizeof out->text - 2u] = '\0';
    out->text[sizeof out->text - 1u] = '\0';
}

bool profile_entry_split(const char *entry, char name[PROFILE_NAME_MAX_LEN], const char **value)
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
    if (length == 0u || length >= PROFILE_NAME_MAX_LEN) {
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

const char *profile_section_value(const profile_section_t *section, const char *wanted)
{
    const char *entry;

    PROFILE_FOR_EACH(entry, section) {
        char        name[PROFILE_NAME_MAX_LEN];
        const char *value;

        if (profile_entry_split(entry, name, &value) && _stricmp(name, wanted) == 0) {
            return value;
        }
    }
    return NULL;
}
