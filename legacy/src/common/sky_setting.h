/* sky_setting.h: the settings of the sky behind a level, one for all levels or one for each.
 *
 * [editor_b3d_compatibility] SkyPerLevel says which. While it is 1 the level being played has keys
 * of its own, "Sky.coruscnt" beside "Sky", and one that has none yet shows what all of them share.
 * The developer panel writes them and editor_b3d_compatibility.dll reads them, so what a key is
 * called stands here once.
 */
#ifndef COMMON_SKY_SETTING_H
#define COMMON_SKY_SETTING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SKY_SETTING_SECTION "editor_b3d_compatibility"
#define SKY_SETTING_KEY_MAX 48u

bool sky_setting_per_level(void);
bool sky_setting_set_per_level(bool on);

/* The level's own key for `key`, or `key` itself without a level's name. */
void sky_setting_key(const char *key, const char *level, char *out, size_t size);

/* The setting in force in the level being played. level_place_resolve() has to have run once in
 * this DLL; without it, and in the menus, it is the one all levels share. */
int32_t sky_setting_read(const char *key, int32_t standard);
bool sky_setting_write(const char *key, int32_t value);

#endif /* COMMON_SKY_SETTING_H */
