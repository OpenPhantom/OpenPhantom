/* floor_probe.c: the engine's own "what is the floor under this point", wrapped for its callers.
 *
 * bapmap_probeFloor is named and typed by the decompilation of this engine:
 *
 *   void bapmap_probeFloor(const vec3 *pos, groundContact *out)
 *
 *   groundContact +0x00  f32 dist   the selected floor's SIGNED height over the probe point.
 *                                   Positive is a floor ABOVE the point, negative is a drop below
 *                                   it, and it is SEEDED to 3.4e38 and only replaced when a floor
 *                                   polygon is actually found under the probe's own x/y. The whole
 *                                   block is 0x88 bytes.
 *
 * Its ACCEPTANCE rule has no downward limit. The 1.0 unit test at 0x004a80d0 rejects floors more
 * than a unit ABOVE the point, the step-up case, and a floor below is taken at any depth.
 *
 * Its reach is still bounded, and not by that rule. Before any of that runs, the function rounds
 * the point to integers, asks the world at 0x008A0060 for the cell containing it, and then walks
 * only the polygons that cell offers. A point outside every cell, as any position well above the
 * level is, yields no candidates at all, so dist keeps its 3.4e38 seed and the answer is
 * indistinguishable from a genuine void.
 *
 * So this answers "is there ground under this point" only for a point the world still contains.
 * cheats_fall_consequences.c asks about the PLAYER, which always is. The free camera asked about
 * the CAMERA, which often is not, and that use has been removed; see the teleport in
 * cheats_free_camera.c for what it cost.
 */
#include "common/floor_probe.h"

#include "common/logging.h"
#include "common/signature.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* Address free; measured ONE match. The prologue's own frame size and the [ebp+0xc] / +0x18 walk
 * of the second argument are what make it unique; there is no shorter distinctive run here.
 *
 * The same function is a detour target: diagnostics puts its own jump on the first seven bytes
 * when its trace is on. Asked for these bytes exactly, the search then found nothing and both
 * callers went back to the behaviour the floor probe exists to replace, in the one session
 * somebody was instrumenting. The detour-aware search accepts the jump and the call goes through
 * the chain like any other. */
static const uint8_t SIG_PROBE_FLOOR[] = {
    0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x7C, 0x57,
    0xC7, 0x45, 0xC8, 0x00, 0x00, 0x00, 0x00,
    0x8B, 0x45, 0x0C, 0x8B, 0x48, 0x18, 0x89, 0x4D, 0xA4,
    0x83, 0x7D, 0xA4, 0x00, 0x74, 0x1E
};

#define PROBE_FLOOR_PROLOGUE 7u     /* push ebp / mov ebp,esp / sub esp,0x7C / push edi */
#define GROUND_CONTACT_SIZE 0x88u
/* Whether the floor the probe found belongs to a mover, a dword beside the distance. The engine's
 * own respawn reads the same word and for the same reason: no line probe can see a mover, so a
 * point that is only standable because a platform happens to be under it right now is not a place
 * to put anything. */
#define GROUND_ON_MOVER_OFFSET 0x18u
#define PROBE_NO_FLOOR      3.0e38f   /* the engine seeds dist to 3.4e38 for "nothing found" */

typedef void (__cdecl *probe_floor_fn_t)(const float *pos, void *out);

static probe_floor_fn_t probe_floor;
static bool             probe_floor_resolved;

/* Resolved lazily rather than at install time: every caller only ever asks while something of
 * theirs is actually in use, so an executable that never opens the panel never pays for it. */
static void floor_probe_resolve(void)
{
    if (probe_floor_resolved) {
        return;
    }
    probe_floor_resolved = true;
    probe_floor = (probe_floor_fn_t)(uintptr_t)signature_find_detour_target(
        SIG_PROBE_FLOOR, NULL, sizeof SIG_PROBE_FLOOR, PROBE_FLOOR_PROLOGUE);
    log_info("the floor probe %s", (probe_floor != NULL)
                 ? "resolved: falls, teleports and spawn spots can all be asked about"
                 : "did NOT resolve, so every caller keeps its old behaviour");
}

/* The one read of the block, shared by the two ways of asking. `dist` is the engine's own signed
 * height of the floor over the probed point and `on_mover` the flag beside it; the callers below
 * differ only in what they make of them. */
static floor_probe_result_t probe_once(const float *position, float *dist, bool *on_mover)
{
    unsigned char ground[GROUND_CONTACT_SIZE];
    uint32_t      mover = 0u;

    if (probe_floor == NULL || position == NULL) {
        return FLOOR_PROBE_UNAVAILABLE;
    }
    memset(ground, 0, sizeof ground);
    probe_floor(position, ground);
    memcpy(dist, ground, sizeof *dist);
    memcpy(&mover, ground + GROUND_ON_MOVER_OFFSET, sizeof mover);

    /* Not compared with 3.4e38 exactly: a sentinel that is merely enormous, or a NaN out of a
     * position that has already gone bad, both have to read as "nothing to land on". */
    if (*dist > PROBE_NO_FLOOR || *dist < -PROBE_NO_FLOOR || *dist != *dist) {
        return FLOOR_PROBE_NONE;
    }
    if (on_mover != NULL) {
        *on_mover = mover != 0u;
    }
    return FLOOR_PROBE_FOUND;
}

floor_probe_result_t floor_probe_offset(const float *position, float *out_offset,
                                        bool *out_on_mover)
{
    float                dist = 0.0f;
    floor_probe_result_t result;

    floor_probe_resolve();
    result = probe_once(position, &dist, out_on_mover);
    if (result == FLOOR_PROBE_FOUND && out_offset != NULL) {
        *out_offset = dist;   /* the engine's own sign: add it to the point to stand on it */
    }
    return result;
}

floor_probe_result_t floor_probe_below(const float *position, float *out_drop)
{
    float                dist = 0.0f;
    floor_probe_result_t result;

    floor_probe_resolve();
    result = probe_once(position, &dist, NULL);
    if (result == FLOOR_PROBE_FOUND && out_drop != NULL) {
        /* Signed the other way round for the caller: they asked how far DOWN it is. A positive
         * dist means the floor is above the point, which is not a drop at all, so it reads zero. */
        *out_drop = (dist < 0.0f) ? -dist : 0.0f;
    }
    return result;
}
