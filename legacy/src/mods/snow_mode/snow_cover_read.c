/* snow_cover_read.c: see snow_cover_read.h.
 *
 * --- The engine's world, as bapmap_cellAt (0x0040D8CB) reads it ---------------------------------
 *   world+0x70  i32  the grid's width, the bound on x   (0x0040D8F1  cmp edx,[ecx+0x70])
 *   world+0x74  i32  its height, the bound on y         (0x0040D902  cmp ecx,[eax+0x74])
 *   world+0x90  the cell pointer array, x + y * width   (0x0040D90E to 0x0040D924)
 *   world+0x9C  the vertex table, 0x20 bytes a vertex, position first (0x0041B215, 0x0041B22B)
 * A world position's cell is its x and y truncated toward zero, the conversion the floor probe
 * makes before it asks bapmap_cellAt; a point at a negative coordinate is outside the grid.
 *
 * --- A cell ------------------------------------------------------------------------------------
 *   +0x00  u8   how many slots
 *   +0x10       the slots, 0x40 bytes each
 * A slot whose first u16 is 0xFFFF (0x0040D595) is a list of faces held elsewhere: its count is
 * the u8 at +0x02 (0x0040D5C1), and entry j's face pointer is at +0x08 + j * 0x0C (0x0040D5CC to
 * 0x0040D5D2), so a slot holds five at most. Any other slot is a face, bapPoly, read here at:
 *   +0x00  u16[4]  its corners' vertex numbers       (0x0041B225)
 *   +0x10  f32[3]  its normal                        (0x00419CE8)
 *   +0x25  u8      how many corners                  (0x0041B190)
 *   +0x28  u8      0x04 rides a mover (0x0041B549), 0x10 never drawn (0x00419BCB)
 *   +0x2B  u8      the blend word; not 0 is see-through, the sorted path's blend (0x0041B9A7)
 *   +0x3C  u16     surface flags; 0x40 is water      (Plr_IsInWater, 0x0044CB2F, 0x0044CB39)
 */
#include "snow_cover_read.h"

#include "snow_field.h"

#include "common/memory.h"

#include <math.h>
#include <string.h>

#define WORLD_KEY_AT       0x70u
#define KEY_WIDTH          0u      /* dword index from WORLD_KEY_AT: +0x70 */
#define KEY_HEIGHT         1u      /* +0x74 */
#define KEY_GRID           8u      /* +0x90 */
#define KEY_VERTICES       11u     /* +0x9C */
#define KEY_DWORDS         12u

/* Far past any retail grid, the largest being 232 by 170. */
#define GRID_MOST_CELLS    0x40000u
#define GRID_MOST_SIDE     2048u

#define CELL_HEADER        0x10u
#define CELL_SLOTS_MOST    255u
#define SLOT_LIST_MARK     0xFFFFu
#define LIST_COUNT         0x02u
#define LIST_FACE          0x08u
#define LIST_STRIDE        0x0Cu
#define LIST_MOST          5u

#define FACE_INDEX         0x00u
#define FACE_NORMAL        0x10u
#define FACE_CORNERS       0x25u
#define FACE_LINK          0x28u
#define FACE_BLEND         0x2Bu
#define FACE_SURFACE       0x3Cu
#define LINK_MOVER         0x04u
#define LINK_HIDDEN        0x10u
#define SURFACE_WATER      0x40u


/* The one cell fallback keeps this many roofs. */
#define COLUMN_ROOFS_MOST  64u

static uint8_t buffer[CELL_HEADER + CELL_SLOTS_MOST * SNOW_SLOT_SIZE];

bool snow_cover_read_key(uint32_t world, snow_world_key_t *key)
{
    uint32_t words[KEY_DWORDS];

    if (world == 0u || !memory_try_read(world + WORLD_KEY_AT, words, sizeof words) ||
        words[KEY_WIDTH] == 0u || words[KEY_HEIGHT] == 0u ||
        words[KEY_WIDTH] > GRID_MOST_SIDE || words[KEY_HEIGHT] > GRID_MOST_SIDE ||
        words[KEY_WIDTH] * words[KEY_HEIGHT] > GRID_MOST_CELLS || words[KEY_GRID] == 0u ||
        words[KEY_VERTICES] == 0u) {
        return false;
    }
    key->world    = world;
    key->width    = words[KEY_WIDTH];
    key->height   = words[KEY_HEIGHT];
    key->grid     = words[KEY_GRID];
    key->vertices = words[KEY_VERTICES];
    return true;
}

void snow_cover_take_face(const uint8_t *record, uint32_t addr, snow_cover_face_t *out)
{
    out->addr = addr;
    memcpy(out->index, record + FACE_INDEX, sizeof out->index);
    memcpy(out->normal, record + FACE_NORMAL, sizeof out->normal);
    memcpy(&out->surface, record + FACE_SURFACE, sizeof out->surface);
    out->corners = record[FACE_CORNERS];
    out->link    = record[FACE_LINK];
    out->blend   = record[FACE_BLEND];
}

bool snow_cover_roof_candidate(const snow_cover_face_t *face)
{
    return face->corners >= 3u && face->corners <= 4u &&
           (face->link & (LINK_MOVER | LINK_HIDDEN)) == 0u &&
           (face->surface & SURFACE_WATER) == 0u && face->blend == 0u;
}

bool snow_cover_floor_candidate(const snow_cover_face_t *face)
{
    float length = sqrtf(face->normal[0] * face->normal[0] + face->normal[1] * face->normal[1] +
                         face->normal[2] * face->normal[2]);

    return face->corners >= 3u && face->corners <= 4u &&
           (face->link & (LINK_MOVER | LINK_HIDDEN)) == 0u && length > 1e-6f &&
           face->normal[2] / length >= SNOW_COVER_NONE;
}

bool snow_cover_read_cell(uint32_t at, bool (*face)(const uint8_t *, uint32_t),
                          bool (*ref)(uint32_t), uint32_t *slots)
{
    uint32_t n;
    uint32_t i;

    if (at == 0u) {
        return true;
    }
    if (!memory_try_read(at, buffer, CELL_HEADER)) {
        return false;
    }
    n = buffer[0];
    if (n == 0u) {
        return true;
    }
    if (!memory_try_read(at + CELL_HEADER, buffer + CELL_HEADER, n * SNOW_SLOT_SIZE)) {
        return false;
    }
    *slots += n;
    for (i = 0; i < n; ++i) {
        const uint8_t *slot = buffer + CELL_HEADER + i * SNOW_SLOT_SIZE;
        uint16_t       first;

        memcpy(&first, slot, sizeof first);
        if (first == SLOT_LIST_MARK) {
            uint32_t count = (slot[LIST_COUNT] < LIST_MOST) ? slot[LIST_COUNT] : LIST_MOST;
            uint32_t j;

            for (j = 0; j < count; ++j) {
                uint32_t addr;

                memcpy(&addr, slot + LIST_FACE + j * LIST_STRIDE, sizeof addr);
                if (addr != 0u && !ref(addr)) {
                    return false;
                }
            }
        } else if (!face(slot, at + CELL_HEADER + i * SNOW_SLOT_SIZE)) {
            return false;
        }
    }
    return true;
}

/* --- The fallback: one cell, its own faces and its lists', read through guarded copies. --- */
static struct {
    const snow_world_key_t *key;
    snow_roof_t             roofs[COLUMN_ROOFS_MOST];
    uint32_t                count;
} column;

static bool column_face(const uint8_t *record, uint32_t addr)
{
    snow_cover_face_t face;
    float             corner[4][3];
    uint32_t          k;

    snow_cover_take_face(record, addr, &face);
    if (column.count >= COLUMN_ROOFS_MOST || !snow_cover_roof_candidate(&face)) {
        return true;
    }
    for (k = 0; k < face.corners; ++k) {
        if (!memory_try_read(column.key->vertices + (uint32_t)face.index[k] * SNOW_VERTEX_STRIDE,
                             corner[k], sizeof corner[k])) {
            return true;
        }
    }
    if (snow_roof_make((const float (*)[3])corner, face.corners, face.normal,
                       &column.roofs[column.count])) {
        ++column.count;
    }
    return true;
}

static bool column_ref(uint32_t addr)
{
    uint8_t record[SNOW_SLOT_SIZE];

    return !memory_try_read(addr, record, sizeof record) || column_face(record, addr);
}

bool snow_cover_column_roofed(const snow_world_key_t *key, const float point[3])
{
    uint32_t cell = 0;
    uint32_t slots = 0;

    if (!(point[0] >= 0.0f) || !(point[1] >= 0.0f) || !(point[0] < (float)key->width) ||
        !(point[1] < (float)key->height) ||
        !memory_try_read(key->grid + ((uint32_t)point[0] + (uint32_t)point[1] * key->width) *
                                         (uint32_t)sizeof(uint32_t),
                         &cell, sizeof cell)) {
        return false;
    }
    column.key   = key;
    column.count = 0u;
    (void)snow_cover_read_cell(cell, column_face, column_ref, &slots);
    return snow_roof_above_any(column.roofs, column.count, point[0], point[1], point[2], 0.0f,
                               SNOW_ROOF_REACH);
}
