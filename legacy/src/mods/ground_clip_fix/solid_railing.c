/* solid_railing.c: the railing of the first level's hangar holds the droid behind it.
 *
 * ============================== What is actually broken =======================================
 *
 * In the Federation ship's fighter bay a battle droid patrols a railed platform beside a ramp. If
 * it loses sight of the player and follows them down, it can walk through the railing and drop.
 *
 * The engine's wall probe stops a body from the front of a face only. Along the ramp the railing
 * is three faces, one a metre. Two look at the platform. The third, in cell (135,130), was built
 * looking away from it, so to anyone on the platform there is no wall there. The railing is drawn
 * all the same. The player can step through that metre too.
 *
 * ============================== What this does ================================================
 *
 * When the probe finds nothing on a step beside that face, it is asked once more with the face
 * turned. The engine has a bit for that, 0x80 in the byte at +0x0F of a polygon, which turns a
 * face for collision and leaves its picture alone. It is put back before anything else runs, so
 * the face keeps its own side as well and now stops a body from both.
 *
 * Turning the face for good was the smaller change and the wrong one: a body coming along the
 * wall from the corridor then walked through the end of the railing from outside.
 *
 * Shots, sight and the camera use other routines and see the face as the level has it.
 */
#include "solid_railing.h"

#include "solid_railing_rule.h"

#include "common/detour.h"
#include "common/ini.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/signature.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* --- 0x0040C1AE  the wall probe: from, to, lift, radius, mask ----------------------------------
 *   55 8B EC 83 EC 2C          the frame, the six bytes a detour replaces
 *   C7 45 F8 <0> C7 45 DC <0>  two locals cleared
 *   8B 45 08 8B 08 89 4D EC    the start of the step
 * The developer menu's no-clip detours this routine as well, and common/detour.c chains the two. */
static const uint8_t SIG_WALL_PROBE[] = {
    0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x2C, 0xC7, 0x45, 0xF8, 0x00, 0x00, 0x00, 0x00, 0xC7, 0x45,
    0xDC, 0x00, 0x00, 0x00, 0x00, 0x8B, 0x45, 0x08, 0x8B, 0x08, 0x89, 0x4D, 0xEC
};
#define WALL_PROBE_PROLOGUE     6u

/* The two places in its body that name the open level: mov ecx,[level] and mov eax,[level]. */
#define WALL_PROBE_LEVEL_FIRST  0x75u
#define WALL_PROBE_LEVEL_SECOND 0xF2u

/* The level's record. */
#define LEVEL_WIDTH     0x70u
#define LEVEL_HEIGHT    0x74u
#define LEVEL_CELLS     0x90u
#define LEVEL_VERTICES  0x9Cu
#define LEVEL_SIDE_MAX  4096u

/* A cell is a header with the number of its polygons in the first byte, then the polygons. */
#define CELL_POLYGONS   0x10u

typedef struct polygon {
    uint16_t vertex[4];
    uint8_t  rest_08[7];
    uint8_t  turn;
    float    normal[3];
    uint8_t  rest_1c[9];
    uint8_t  vertex_count;
    uint8_t  rest_26[0x1A];
} polygon_t;
_Static_assert(sizeof(polygon_t) == 0x40, "a polygon is 0x40 bytes");
_Static_assert(offsetof(polygon_t, turn) == 0x0F, "the turn bit is in the byte at +0x0F");
_Static_assert(offsetof(polygon_t, normal) == 0x10, "the normal is at +0x10");
_Static_assert(offsetof(polygon_t, vertex_count) == 0x25, "the corner count is at +0x25");

#define VERTEX_STRIDE   0x20u

static struct {
    detour_t  probe;
    uintptr_t level_cell;
    uint32_t  held;
} railing;

static bool polygon_is_railing(const polygon_t *polygon, uint32_t vertices)
{
    float    corners[RAILING_CORNERS][3];
    uint32_t i;

    if (polygon->vertex_count != RAILING_CORNERS) {
        return false;
    }
    for (i = 0; i < RAILING_CORNERS; ++i) {
        if (!memory_try_read(vertices + polygon->vertex[i] * VERTEX_STRIDE, corners[i],
                             sizeof corners[i])) {
            return false;
        }
    }
    return railing_is_face((const float (*)[3])corners, polygon->normal, polygon->vertex_count,
                           polygon->turn);
}

/* The turn byte of the railing in the level that is open, or 0. Looked up on every step beside the
 * cell: nothing is kept, so a new level or a loaded game needs no notice. */
static uintptr_t find_turn_byte(void)
{
    uint32_t level = 0;
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t cells = 0;
    uint32_t vertices = 0;
    uint32_t cell = 0;
    uint8_t  count = 0;
    uint32_t i;

    if (!memory_try_read_u32(railing.level_cell, &level) || level == 0u ||
        !memory_try_read_u32(level + LEVEL_WIDTH, &width) ||
        !memory_try_read_u32(level + LEVEL_HEIGHT, &height) ||
        width <= RAILING_CELL_X || width > LEVEL_SIDE_MAX ||
        height <= RAILING_CELL_Y || height > LEVEL_SIDE_MAX ||
        !memory_try_read_u32(level + LEVEL_CELLS, &cells) || cells == 0u ||
        !memory_try_read_u32(level + LEVEL_VERTICES, &vertices) || vertices == 0u ||
        !memory_try_read_u32(cells + (RAILING_CELL_X + RAILING_CELL_Y * width) * sizeof(uint32_t),
                             &cell) || cell == 0u ||
        !memory_try_read_u8(cell, &count)) {
        return 0;
    }
    for (i = 0; i < count; ++i) {
        const uintptr_t at = cell + CELL_POLYGONS + i * sizeof(polygon_t);
        polygon_t       polygon;

        if (!memory_try_read(at, &polygon, sizeof polygon)) {
            return 0;
        }
        if (polygon_is_railing(&polygon, vertices)) {
            return at + offsetof(polygon_t, turn);
        }
    }
    return 0;
}

static void *__cdecl hook_wall_probe(const float *from, const float *to, float lift, float radius,
                                     uint32_t mask)
{
    railing_probe_t original = (railing_probe_t)railing.probe.original;
    void           *hit = original(from, to, lift, radius, mask);
    uintptr_t       turn;

    if (hit != NULL || !railing_near(to[0], to[1], mask)) {
        return hit;
    }
    turn = find_turn_byte();
    if (turn == 0) {
        return NULL;
    }
    hit = railing_ask_turned(original, (volatile uint8_t *)turn, from, to, lift, radius, mask);
    if (hit != NULL && railing.held++ == 0u) {
        log_info("the hangar railing held someone at %.2f %.2f %.2f, where the level has no wall "
                 "to stop them; said once", (double)from[0], (double)from[1], (double)from[2]);
    }
    return hit;
}

bool solid_railing_install(void)
{
    uintptr_t site;
    uint32_t  first = 0;
    uint32_t  second = 0;

    if (!ini_read_bool("ground_clip_fix", "SolidRailing", true)) {
        log_info("SolidRailing=0, one metre of the hangar railing in the first level lets a droid "
                 "through");
        return false;
    }
    site = signature_find_detour_target(SIG_WALL_PROBE, NULL, sizeof SIG_WALL_PROBE,
                                        WALL_PROBE_PROLOGUE);
    if (site == 0 ||
        !memory_read_image_cell(site + WALL_PROBE_LEVEL_FIRST, sizeof(uint32_t), &first) ||
        !memory_read_image_cell(site + WALL_PROBE_LEVEL_SECOND, sizeof(uint32_t), &second) ||
        first != second) {
        log_warning("the wall probe did not resolve (%08X), so one metre of the hangar railing in "
                    "the first level lets a droid through", (unsigned)site);
        return false;
    }
    railing.level_cell = (uintptr_t)first;
    if (!detour_install(&railing.probe, site, (const void *)hook_wall_probe,
                        WALL_PROBE_PROLOGUE)) {
        log_warning("the wall probe at %08X could not be detoured, so one metre of the hangar "
                    "railing in the first level lets a droid through", (unsigned)site);
        return false;
    }
    log_info("the hangar railing in the first level stops a body from both sides (wall probe at "
             "%08X)", (unsigned)site);
    return true;
}
