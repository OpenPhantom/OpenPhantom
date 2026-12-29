/* sky_setting.c: see sky_setting.h. */
#include "sky_setting.h"

#include "ini.h"
#include "level_place.h"
#include "text.h"

#define PER_LEVEL_KEY "SkyPerLevel"

bool sky_setting_per_level(void)
{
    return ini_read_bool(SKY_SETTING_SECTION, PER_LEVEL_KEY, false);
}

bool sky_setting_set_per_level(bool on)
{
    return ini_write_int(SKY_SETTING_SECTION, PER_LEVEL_KEY, on ? 1 : 0);
}

void sky_setting_key(const char *key, const char *level, char *out, size_t size)
{
    if (level != NULL && level[0] != '\0') {
        text_format(out, size, "%s.%s", key, level);
    } else {
        text_format(out, size, "%s", key);
    }
}

/* The key to use now. False when it is the shared one. */
static bool level_key(const char *key, char *out, size_t size)
{
    char level[32];
    int  index;

    if (!sky_setting_per_level() || !level_place_name(&index, level, sizeof level)) {
        return false;
    }
    sky_setting_key(key, level, out, size);
    return true;
}

int32_t sky_setting_read(const char *key, int32_t standard)
{
    char    own[SKY_SETTING_KEY_MAX];
    int32_t shared = ini_read_int(SKY_SETTING_SECTION, key, standard);

    return level_key(key, own, sizeof own) ? ini_read_int(SKY_SETTING_SECTION, own, shared)
                                           : shared;
}

bool sky_setting_write(const char *key, int32_t value)
{
    char own[SKY_SETTING_KEY_MAX];

    return ini_write_int(SKY_SETTING_SECTION,
                         level_key(key, own, sizeof own) ? own : key, value);
}
