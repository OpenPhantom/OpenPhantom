/* pad_layout_live.c: see pad_layout_live.h. The VAs in the comments are retail WMAIN.EXE's. */
#include "pad_layout_live.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/patch.h"
#include "common/signature.h"

#include <stddef.h>
#include <string.h>

#define X 0x00   /* a wildcard byte in a pattern; its mask byte is 0x00 */

/* The start of the game's input, 0x00464AE9. Found for its calls: it reads JOYENABLE and hands it
 * to the setter, loads the key table, then the pad table, and raises its own "started" cell. */
static const uint8_t SIG_INPUT_STARTUP[] = {
    0x55, 0x8B, 0xEC, 0x51, 0x83, 0x3D, X, X, X, X, 0x00,       /* cmp [started],0            */
    0x74, 0x07, 0xB8, 0x01, 0x00, 0x00, 0x00, 0xEB, 0x54,
    0xE8, X, X, X, X, 0x85, 0xC0,                               /* the device layer           */
    0x75, 0x07, 0xB8, 0x01, 0x00, 0x00, 0x00, 0xEB, 0x44,
    0x8D, 0x45, 0xFC, 0x50, 0x6A, 0x01, 0x68, X, X, X, X,       /* JOYENABLE, default 1       */
    0xE8, X, X, X, X, 0x83, 0xC4, 0x0C,
    0x8B, 0x4D, 0xFC, 0x51, 0xE8, X, X, X, X, 0x83, 0xC4, 0x04, /* the setter at +0x3B        */
    0xE8, X, X, X, X, 0xE8, X, X, X, X,
    0xE8, X, X, X, X,                                           /* the pad table at +0x4D     */
    0xC7, 0x05, X, X, X, X, 0x01, 0x00, 0x00, 0x00              /* mov [started],1            */
};
static const uint8_t MSK_INPUT_STARTUP[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF,
    0xFF, 0, 0, 0, 0, 0xFF, 0, 0, 0, 0,
    0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_INPUT_STARTUP == 92u, "the length measured against the bytes");
_Static_assert(sizeof SIG_INPUT_STARTUP == sizeof MSK_INPUT_STARTUP, "mask length");
#define STARTUP_STARTED_CELL 0x06u
#define STARTUP_ENABLE_CALL  0x3Bu
#define STARTUP_KEYS_CALL    0x48u
#define STARTUP_LOAD_CALL    0x4Du

/* The keyboard table's loader, 0x0046951A, called just before the pad's: its frame and the walk
 * over the table's 124 rows. The witness for the call above it. */
static const uint8_t SIG_LOAD_KEY_TABLE[] = {
    0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x20, 0x53, 0x56, 0x57, 0xC7, 0x45, 0xF8, 0x00, 0x00, 0x00, 0x00,
    0xEB, 0x09, 0x8B, 0x45, 0xF8, 0x83, 0xC0, 0x01, 0x89, 0x45, 0xF8, 0x83, 0x7D, 0xF8, 0x7C
};
/* push ebp / mov ebp,esp / sub esp,20h: what a jump put there by another patch would cover. */
#define LOAD_KEY_TABLE_PROLOGUE 6u

/* The pad table's loader, 0x004698D3: the second witness for the call above. */
static const uint8_t SIG_LOAD_PAD_TABLE[] = {
    0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x38, 0x8D, 0x45, 0xF8, 0x50, 0x8D, 0x4D, 0xFC, 0x51,
    0xE8, X, X, X, X, 0x83, 0xC4, 0x08, 0x85, 0xC0, 0x75, 0x05   /* no pad answers: leave     */
};
static const uint8_t MSK_LOAD_PAD_TABLE[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_LOAD_PAD_TABLE == sizeof MSK_LOAD_PAD_TABLE, "mask length");
/* push ebp / mov ebp,esp / sub esp,38h: the bytes a jump put there by another patch would cover.
 * The check at the address needs a length above nought, and refuses nought. */
#define LOAD_PAD_TABLE_PROLOGUE 6u

/* The switch between the game's binding sets, 0x004658C1: play, menus, dialogue. It leaves at
 * once when the set asked for is the one its cell names; otherwise it closes the devices, drops
 * every binding, installs that set from the tables and opens the devices again. */
static const uint8_t SIG_SET_INPUT_MODE[] = {
    0x55, 0x8B, 0xEC, 0x51, 0xA1, X, X, X, X, 0x3B, 0x45, 0x08, 0x75, 0x02, 0xEB, 0x4A
};
static const uint8_t MSK_SET_INPUT_MODE[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_SET_INPUT_MODE == sizeof MSK_SET_INPUT_MODE, "mask length");
#define SET_MODE_CELL 0x05u

#undef X

typedef void(__cdecl *set_enable_fn_t)(int32_t enabled);
typedef void(__cdecl *load_table_fn_t)(void);   /* either table's loader */
typedef void(__cdecl *set_mode_fn_t)(int32_t mode);

static struct {
    bool            tried;
    bool            found;
    set_enable_fn_t set_enable;
    load_table_fn_t load_keys;
    load_table_fn_t load_table;
    set_mode_fn_t   set_mode;
    uint32_t        started_cell;
    uint32_t        mode_cell;
} live;

static bool resolve(void)
{
    uintptr_t startup;
    uintptr_t set_mode;
    uintptr_t enable = 0;
    uintptr_t keys   = 0;
    uintptr_t load   = 0;

    if (live.tried) {
        return live.found;
    }
    live.tried = true;

    startup  = signature_find_unique(SIG_INPUT_STARTUP, MSK_INPUT_STARTUP,
                                     sizeof SIG_INPUT_STARTUP);
    set_mode = signature_find_unique(SIG_SET_INPUT_MODE, MSK_SET_INPUT_MODE,
                                     sizeof SIG_SET_INPUT_MODE);
    if (startup == 0 || set_mode == 0 ||
        !patch_read_call_target(startup + STARTUP_ENABLE_CALL, &enable) ||
        !patch_read_call_target(startup + STARTUP_KEYS_CALL, &keys) ||
        !patch_read_call_target(startup + STARTUP_LOAD_CALL, &load) ||
        signature_find_at(keys, SIG_LOAD_KEY_TABLE, NULL, sizeof SIG_LOAD_KEY_TABLE,
                          LOAD_KEY_TABLE_PROLOGUE) == 0 ||
        signature_find_at(load, SIG_LOAD_PAD_TABLE, MSK_LOAD_PAD_TABLE, sizeof SIG_LOAD_PAD_TABLE,
                          LOAD_PAD_TABLE_PROLOGUE) == 0 ||
        !memory_is_executable_range(enable, 1u) ||
        !memory_read_image_cell(startup + STARTUP_STARTED_CELL, sizeof(int32_t),
                                &live.started_cell) ||
        !memory_read_image_cell(set_mode + SET_MODE_CELL, sizeof(int32_t), &live.mode_cell)) {
        log_warning("the game's own pad binding routines were not found, so a controller layout "
                    "chosen in the panel is written to obi.ini and takes effect on the next start");
        return false;
    }
    live.set_enable = (set_enable_fn_t)enable;
    live.load_keys  = (load_table_fn_t)keys;
    live.load_table = (load_table_fn_t)load;
    live.set_mode   = (set_mode_fn_t)set_mode;
    live.found      = true;
    return true;
}

bool pad_layout_live_available(void)
{
    return resolve();
}

bool pad_layout_live_apply(int32_t enabled)
{
    int32_t started = 0;
    int32_t mode    = 0;
    int32_t other;

    if (!resolve() || !memory_try_read(live.started_cell, &started, sizeof started) ||
        started == 0 || !memory_try_read(live.mode_cell, &mode, sizeof mode)) {
        return false;
    }
    live.set_enable(enabled);
    live.load_keys();
    live.load_table();

    /* The switch does nothing for the set already in force, so its cell is told another one
     * first. It writes the cell itself on the way out. */
    other = ~mode;
    if (!memory_try_write(live.mode_cell, &other, sizeof other)) {
        return false;
    }
    live.set_mode(mode);
    return true;
}
