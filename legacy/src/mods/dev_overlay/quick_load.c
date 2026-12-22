/* quick_load.c: see quick_load.h. */
#include "quick_load.h"

#include "chat_key_row.h"
#include "cheats_openphantom.h"
#include "overlay_input.h"
#include "overlay_key_name.h"
#include "overlay_notice.h"
#include "play_banner.h"
#include "play_frame.h"
#include "play_values.h"
#include "spawn_keys.h"

#include "common/ini.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/patch.h"
#include "common/signature.h"

#include <string.h>

#include <windows.h>

#define PLAY_SECTION   "gameplay"
#define KEY_NAME       "QuickLoadKey"
#define KEY_STANDARD   VK_F9
#define KEY_GAME_SAVES VK_F5
#define QUICK_SLOT     0
#define REFUSAL_MS     2500u

#define X 0x00   /* a masked byte in the patterns below */

/* --- 0x00451936  loads a slot: every module is told the level ends, then the save is read --------
 *   55 8B EC 6A 06 6A 00 E8 <rel32> 83 C4 08
 *   6A 00 8B 45 08 50 E8 <rel32>   the slot's path, 0x00451FE9              (+0x15)
 *   83 C4 04 50 E8 <rel32>         read back, 0x0045158F
 *   83 C4 08 5D C3 */
static const uint8_t SIG_LOAD[] = {
    0x55, 0x8B, 0xEC, 0x6A, 0x06, 0x6A, 0x00, 0xE8, X, X, X, X, 0x83, 0xC4, 0x08, 0x6A, 0x00,
    0x8B, 0x45, 0x08, 0x50, 0xE8, X, X, X, X, 0x83, 0xC4, 0x04, 0x50, 0xE8, X, X, X, X, 0x83,
    0xC4, 0x08, 0x5D, 0xC3
};
static const uint8_t MSK_LOAD[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_LOAD == sizeof MSK_LOAD, "mask length");
#define LOAD_PATH_CALL 0x15u

/* --- 0x0043F667  Escape asks whether the pause menu may open --------------------------------------
 *   83 7D F8 1B 74 02 EB 3E
 *   83 3D <status> 02 75 0E        a level is being played
 *   E8 <rel32> 85 C0               the player is dead, 0x00451256           (+0x11) */
static const uint8_t SIG_DEAD[] = {
    0x83, 0x7D, 0xF8, 0x1B, 0x74, 0x02, 0xEB, 0x3E, 0x83, 0x3D, X, X, X, X, 0x02, 0x75, 0x0E,
    0xE8, X, X, X, X, 0x85, 0xC0
};
static const uint8_t MSK_DEAD[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF,
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_DEAD == sizeof MSK_DEAD, "mask length");
#define DEAD_STATUS_CELL 0x0Au
#define DEAD_CALL        0x11u
#define LEVEL_IS_PLAYED  2

#undef X

typedef int32_t (__cdecl *load_slot_fn_t)(int32_t slot);
typedef const char *(__cdecl *slot_path_fn_t)(int32_t slot);
typedef int32_t (__cdecl *player_is_dead_fn_t)(void);

enum { SITE_LOAD, SITE_DEAD, SITE_COUNT };

static signature_t sites[SITE_COUNT] = {
    SIGNATURE_ENTRY_MASKED("load a slot", SIG_LOAD, MSK_LOAD),
    SIGNATURE_ENTRY_MASKED("the pause menu's own questions", SIG_DEAD, MSK_DEAD)
};

static struct {
    bool                    available;
    bool                    asked;
    int32_t                 key;
    load_slot_fn_t          load;
    slot_path_fn_t          path;
    player_is_dead_fn_t     dead;
    const volatile int32_t *status;
} quick;

/* The head of a save file: its mark, then the length of what follows, the version and the
 * subversion, all of which the engine compares before it reads on (0x0045158F). */
typedef struct save_head {
    char     mark[8];
    uint32_t length;
    uint8_t  version;
    uint8_t  gap;
    uint16_t subversion;
    uint32_t unused[2];
} save_head_t;
_Static_assert(sizeof(save_head_t) == QUICK_LOAD_HEADER_SIZE, "the head of a save");

bool quick_load_header_is_good(const uint8_t *bytes, size_t size)
{
    save_head_t head;

    if (bytes == NULL || size < sizeof head) {
        return false;
    }
    memcpy(&head, bytes, sizeof head);
    return memcmp(head.mark, "ZANZIBAR", sizeof head.mark) == 0 && head.version == 2u &&
           head.subversion == 3u && head.length == 0x1A8u;
}

static bool save_can_be_read(void)
{
    const char *path = quick.path(QUICK_SLOT);
    uint8_t     bytes[QUICK_LOAD_HEADER_SIZE];
    DWORD       got = 0;
    HANDLE      file;
    bool        read;

    if (path == NULL) {
        return false;
    }
    file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }
    read = ReadFile(file, bytes, sizeof bytes, &got, NULL) != 0;
    (void)CloseHandle(file);
    return read && quick_load_header_is_good(bytes, got);
}

bool quick_load_level_is_played(void)
{
    return quick.available && *quick.status == LEVEL_IS_PLAYED && quick.dead() == 0;
}

static const char *why_not(void)
{
    if (play_in_session()) {
        return "No quick load in a multiplayer session";
    }
    if (!play_frame_game_runs() || !quick_load_level_is_played() ||
        cheats_openphantom_is_on(CHEATS_OWN_FREECAM)) {
        return "No quick load right now";
    }
    return save_can_be_read() ? NULL : "There is no quick save yet: F5 makes one";
}

void quick_load_ask(void)
{
    if (quick.available) {
        quick.asked = true;
    }
}

/* The engine's own pause menu does the same three things round this call: the flag that stops the
 * simulation goes up, the slot is read, and the flag comes down again. Without the last the level
 * would stand still, because loading one raises it. */
void quick_load_frame(void)
{
    const char *reason;

    if (!quick.asked) {
        return;
    }
    quick.asked = false;
    reason = why_not();
    if (reason != NULL) {
        log_info("quick load refused: %s", reason);
        play_banner_say(reason, REFUSAL_MS);
        return;
    }
    log_info("quick load: reading the first slot");
    cheats_openphantom_reset_fall_state();
    play_frame_set_paused(true);
    if (quick.load(QUICK_SLOT) != 0) {
        log_warning("the engine could not finish the quick load");
    }
    play_frame_set_paused(false);
}

/* ---------------------------------------------------------------------------------------------- */

static bool key_refused(int32_t virtual_key)
{
    return virtual_key == KEY_GAME_SAVES || spawn_keys_refused(SPAWN_KEY_PLACE, virtual_key) ||
           spawn_keys_is(SPAWN_KEY_PLACE, virtual_key) || chat_key_row_get() == virtual_key;
}

static void load_key(void)
{
    char    text[32];
    int32_t key = 0;

    /* A player who gave F9 to something else before this feature existed keeps it there. */
    quick.key = key_refused(KEY_STANDARD) ? 0 : KEY_STANDARD;
    if (!ini_read_string(PLAY_SECTION, KEY_NAME, "", text, sizeof text) || text[0] == '\0') {
        return;
    }
    if (strcmp(text, "0") == 0) {
        quick.key = 0;
        return;
    }
    if (!overlay_key_from_name(text, &key) || key_refused(key)) {
        log_warning("QuickLoadKey=%s is not a key that can be taken, so quick load keeps its own",
                    text);
        return;
    }
    quick.key = key;
}

void quick_load_install(void)
{
    uintptr_t path = 0u;
    uintptr_t dead = 0u;
    uint32_t  status = 0u;

    load_key();
    if (signature_resolve_table(sites, SITE_COUNT) != SITE_COUNT ||
        !patch_read_call_target(sites[SITE_LOAD].address + LOAD_PATH_CALL, &path) ||
        !patch_read_call_target(sites[SITE_DEAD].address + DEAD_CALL, &dead) ||
        !memory_read_image_cell(sites[SITE_DEAD].address + DEAD_STATUS_CELL, sizeof status,
                                &status) ||
        !play_frame_is_available()) {
        log_warning("the engine's load did not resolve, so there is no quick load");
        return;
    }
    quick.load      = (load_slot_fn_t)sites[SITE_LOAD].address;
    quick.path      = (slot_path_fn_t)path;
    quick.dead      = (player_is_dead_fn_t)dead;
    quick.status    = (const volatile int32_t *)(uintptr_t)status;
    quick.available = true;
}

bool quick_load_is_available(void)
{
    return quick.available;
}

int32_t quick_load_key(void)
{
    return quick.key;
}

bool quick_load_key_is(int32_t virtual_key)
{
    return quick.available && quick.key != 0 && quick.key == virtual_key;
}

bool quick_load_take(int32_t virtual_key, bool repeat)
{
    if (!quick_load_key_is(virtual_key) || play_in_session() || *quick.status != LEVEL_IS_PLAYED) {
        return false;
    }
    if (!repeat) {
        quick_load_ask();
    }
    return true;
}

bool quick_load_key_bind(int32_t virtual_key)
{
    char name[32];

    if (virtual_key != 0 && key_refused(virtual_key)) {
        overlay_notice_say("Refused: that key is taken by the game, the panel or a mode");
        return false;
    }
    quick.key = virtual_key;
    overlay_key_name(virtual_key, name, sizeof name);
    log_info("QuickLoadKey is now %s", virtual_key != 0 ? name : "unbound");
    if (!ini_write_int(PLAY_SECTION, KEY_NAME, virtual_key)) {
        overlay_notice_say("That key works now, but could not be saved to the file");
        return false;
    }
    return true;
}
