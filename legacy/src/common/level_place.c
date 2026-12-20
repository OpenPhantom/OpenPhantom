/* level_place.c: see level_place.h. Each pattern below matches once in the retail image. */
#include "common/level_place.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/signature.h"

#include <ctype.h>
#include <stdint.h>
#include <string.h>

#define X 0x00

/* --- 0x0043EC52  campaign_run's new game load, read for the level's name -------------------
 *   8B 15 <index>   mov edx,[g_campaignLevelIndex]          (+0x02)
 *   6B D2 0C        imul edx,edx,12                         three pointers a row
 *   8B 82 <table>   mov eax,[edx+g_levelOrder]              the row's .b3d path (+0x0B)
 *   50 68
 * A save load copies the saved campaign block over the index and loads its row's path too
 * (0x0043FA5A to 0x0043FA71), and dev_overlay's start level sets the index before it loads, so
 * the index names the level being played in both. Rows 0 to 10 are the eleven levels, the first
 * level\fedship.b3d and the third level\gunga.b3d; what follows row 10 is other data. */
static const uint8_t SIG_LEVEL_ROW[] = {
    0x8B, 0x15, X, X, X, X, 0x6B, 0xD2, 0x0C, 0x8B, 0x82, X, X, X, X, 0x50, 0x68
};
static const uint8_t MSK_LEVEL_ROW[] = {
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_LEVEL_ROW == sizeof MSK_LEVEL_ROW, "mask length");
#define LEVEL_INDEX_OPERAND 0x02u
#define LEVEL_TABLE_OPERAND 0x0Bu
#define LEVEL_ROWS          11
#define LEVEL_ROW_STRIDE    12u
#define LEVEL_PATH_MOST     40u

/* --- 0x0043E9FB  sys_frame composes the view's eye ----------------------------------------------
 *   A1 <view>       mov eax,[gViewCurState]                 (+0x01)
 *   50 E8 <rel32>   push eax / call bapview_buildEye (0x004181B9)
 *   83 C4 04 E8 <rel32> E8 <rel32> 83 3D
 * bapview_buildEye adds the offset to the anchor at view+0x14 and stores the eye at view+0x24
 * (0x00418239 to 0x0041829B): the anchor is the point the camera follows, the player in play. */
static const uint8_t SIG_VIEW[] = {
    0xA1, X, X, X, X, 0x50, 0xE8, X, X, X, X, 0x83, 0xC4, 0x04, 0xE8, X, X, X, X,
    0xE8, X, X, X, X, 0x83, 0x3D
};
static const uint8_t MSK_VIEW[] = {
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0, 0, 0, 0, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_VIEW == sizeof MSK_VIEW, "mask length");
#define VIEW_CELL_OPERAND   0x01u
#define VIEW_ANCHOR         0x14u

#undef X

static struct {
    uintptr_t index_cell;
    uintptr_t table;
    uintptr_t view_cell;
} level;

bool level_place_resolve(void)
{
    uintptr_t row = signature_find_unique(SIG_LEVEL_ROW, MSK_LEVEL_ROW, sizeof SIG_LEVEL_ROW);
    uintptr_t view = signature_find_unique(SIG_VIEW, MSK_VIEW, sizeof SIG_VIEW);
    uint32_t  index = 0;
    uint32_t  table = 0;
    uint32_t  cell = 0;

    if (row != 0 &&
        memory_read_image_cell(row + LEVEL_INDEX_OPERAND, sizeof(int32_t), &index) &&
        memory_read_image_cell(row + LEVEL_TABLE_OPERAND, LEVEL_ROWS * LEVEL_ROW_STRIDE,
                               &table)) {
        level.index_cell = (uintptr_t)index;
        level.table      = (uintptr_t)table;
    } else {
        log_warning("the level table did not resolve, so the level being played has no name");
    }
    if (view != 0 && memory_read_image_cell(view + VIEW_CELL_OPERAND, sizeof(uint32_t), &cell)) {
        level.view_cell = (uintptr_t)cell;
    } else {
        log_warning("the view state did not resolve, so nothing knows where the player stands");
    }
    return level.table != 0;
}

bool level_place_name(int *index, char *stem, size_t size)
{
    int32_t  row = -1;
    uint32_t path = 0;
    char     text[LEVEL_PATH_MOST];
    char    *name;
    size_t   n;

    if (level.table == 0 || size == 0u ||
        !memory_try_read(level.index_cell, &row, sizeof row) || row < 0 || row >= LEVEL_ROWS ||
        !memory_try_read(level.table + (uint32_t)row * LEVEL_ROW_STRIDE, &path, sizeof path) ||
        path == 0u || !memory_try_read(path, text, sizeof text - 1u)) {
        return false;
    }
    text[sizeof text - 1u] = '\0';
    name = strrchr(text, '\\');
    name = (name != NULL) ? name + 1 : text;
    for (n = 0; name[n] != '\0' && name[n] != '.' && n + 1u < size; ++n) {
        stem[n] = (char)tolower((unsigned char)name[n]);
    }
    stem[n] = '\0';
    *index = (int)row;
    return n > 0u;
}

bool level_place_anchor(float out[3])
{
    uint32_t view = 0;

    return level.view_cell != 0 && memory_try_read(level.view_cell, &view, sizeof view) &&
           view != 0u && memory_try_read((uintptr_t)view + VIEW_ANCHOR, out, 3u * sizeof(float));
}
