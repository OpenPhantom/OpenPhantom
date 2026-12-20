/* snow_floor.c: see snow_floor.h. */
#include "snow_floor.h"

#include "snow_cover.h"
#include "snow_cutout.h"
#include "snow_field.h"
#include "snow_settle.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/world_draw.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* --- The face record, bapPoly, 0x40 bytes -----------------------------------------------------
 * Only the fields this module reads, each where bapvrt_submitWorld (0x0041B070) or the facing
 * test before it reads it:
 *   +0x00 u16  index of the face's first world vertex       0x0041B225
 *   +0x08 i16  the material, its corners on the page     0x0041B24D
 *   +0x0F u8   0x40 draws the face unlit at full brightness  0x0041B1C1, used at 0x0041B7A0
 *   +0x10 f32  the normal, x y z                             0x00419CE8 to 0x00419CEE
 *   +0x28 u8   0x04 the face rides a mover                   0x0041B549
 *   +0x2C u16  0x0001 animated texture coordinates           0x0041B288
 *              0x0008 exempt from the facing test            0x00419C04
 *   +0x2E u8   0x03 the wave light of water, 0x04 the halo   0x0041B85C, 0x0041B7B2
 * Water, light panels, faces whose texture scrolls, faces that move and faces with see-through
 * holes in their picture get no snow. */
#define POLY_FIRST_VERTEX   0x00u
#define POLY_MATERIAL       0x08u
#define POLY_DRAW_FLAGS     0x0Fu
#define POLY_NORMAL         0x10u
#define POLY_LINK_BITS      0x28u
#define POLY_RENDER_FLAGS   0x2Cu
#define POLY_REGION         0x2Eu
#define POLY_READ_SIZE      0x30u

#define DRAW_UNLIT          0x40u
#define LINK_MOVER          0x04u
#define RENDER_UV_ANIMATED  0x0001u
#define RENDER_NO_FACING    0x0008u
#define REGION_WAVE_OR_HALO 0x07u

/* The world record keeps its vertex array at +0x9C, 0x20 bytes a vertex with the position at
 * +0x00 (0x0041B215 and the `shl ecx,5` at 0x0041B22B). */
#define WORLD_VERTICES      0x9Cu
#define WORLD_VERTEX_STRIDE 0x20u

/* The face's transformed vertices sit on bapvrt_submitWorld's stack at [esp+0x360] (0x0041B993),
 * and its frame ends at [esp+0x760]: room for 32. A face that arrives with more is not the call
 * this module was written against, and is left alone. */
#define FACE_MOST_VERTICES  32u

/* Each list holds 2730 triangles; when one fills it is drawn there and then, between two faces,
 * and begins again. */
#define LIST_VERTICES       8190u
#define LIST_PLAIN          0u
#define LIST_FOGGED         1u

/* The depth compare cell's values (0x00487684, 0x00488012, 0x0048801E): 2 LESS and 8 LESSEQUAL
 * on a device without GREATER, 0x10 GREATER and 0x40 GREATEREQUAL on every other. */
#define COMPARE_LESS        2u
#define COMPARE_LESS_EQUAL  8u
#define COMPARE_GREATER_EQUAL 0x40u

/* What the overlay keeps of the world's word: everything but depth writes, fog (set per list),
 * the texture blend bits and ZBIAS. */
#define OVERLAY_DROPS (WORLD_STATE_Z_WRITE | WORLD_STATE_FOG | WORLD_STATE_DECAL | \
                       WORLD_STATE_MODULATE_A | WORLD_STATE_BLEND_MODE | WORLD_STATE_Z_BIAS)

typedef int32_t (__cdecl *draw_ngon_fn_t)(const world_tl_vertex_t *vertices, int32_t count,
                                          int32_t clip);

typedef struct floor_list {
    world_tl_vertex_t vertices[LIST_VERTICES];
    uint32_t          count;
} floor_list_t;

static struct {
    const snow_engine_t *engine;
    draw_ngon_fn_t       original;
    uintptr_t            expected_return;
    bool                 active;
    bool                 drawing;
    bool                 failed;
    bool                 reported;
    bool                 warned_size;
    bool                 warned_depth;
    float                eye[3];
    float                strength;
    uintptr_t            vertices;
    uint32_t             faces;
    uint32_t             sheltered;    /* upward faces left bare under a roof */
    uint32_t             cutouts;      /* upward faces left bare for the holes in them */
    uint32_t             flushes;
    uint32_t             triangles[2];
    floor_list_t         lists[2];
} floor_state;

static void clear_lists(void)
{
    floor_state.lists[LIST_PLAIN].count  = 0u;
    floor_state.lists[LIST_FOGGED].count = 0u;
}

/* The engine's own depth compare with equality let through: GREATEREQUAL or LESSEQUAL, the rule
 * the deferred flush applies at 0x00488007 so a decal at its face's exact depth passes. */
static uint32_t relaxed_compare(uint32_t compare)
{
    return (compare == COMPARE_LESS || compare == COMPARE_LESS_EQUAL)
           ? COMPARE_LESS_EQUAL : COMPARE_GREATER_EQUAL;
}

/* The state applier sends the depth function only when the depth bits change (0x0048840D), so
 * the depth write is switched on and off around the draw to make it send the relaxed compare,
 * and again afterwards to send the engine's own back. */
static void draw_lists(uint32_t world)
{
    const snow_engine_t *e = floor_state.engine;
    uint32_t base = (world & ~OVERLAY_DROPS) | WORLD_STATE_BLEND;
    uint32_t first = (floor_state.lists[LIST_PLAIN].count != 0u) ? base : base | WORLD_STATE_FOG;
    uint32_t compare = *e->z_compare;
    void    *texture = world_draw_unbind();
    uint32_t before;
    uint32_t which;
    bool     drawn = true;

    *e->z_compare = relaxed_compare(compare);
    before = world_draw_apply_state(first | WORLD_STATE_Z_WRITE);
    for (which = LIST_PLAIN; which <= LIST_FOGGED; ++which) {
        floor_list_t *list = &floor_state.lists[which];

        if (list->count == 0u) {
            continue;
        }
        (void)world_draw_apply_state(base | ((which == LIST_FOGGED) ? WORLD_STATE_FOG : 0u));
        drawn = world_draw_triangles(list->vertices, list->count, WORLD_DRAW_CLIPPED) && drawn;
        floor_state.triangles[which] += list->count / 3u;
    }
    *e->z_compare = compare;
    (void)world_draw_apply_state(before | WORLD_STATE_Z_WRITE);
    if ((before & WORLD_STATE_Z_WRITE) == 0u) {
        (void)world_draw_apply_state(before);
    }
    world_draw_rebind(texture);
    ++floor_state.flushes;
    if (!drawn) {
        floor_state.failed = true;
        log_error("DrawPrimitive refused the snow on the floors with %08X, so floors get no "
                  "more snow until the game is restarted", (unsigned)world_draw_error());
    }
}

static void flush_lists(void)
{
    uint32_t world = world_draw_world_state();
    uint32_t depth = WORLD_STATE_Z_TEST | WORLD_STATE_Z_WRITE;

    if (floor_state.lists[LIST_PLAIN].count == 0u && floor_state.lists[LIST_FOGGED].count == 0u) {
        return;
    }
    if ((world & depth) != depth) {
        /* 0x8033, a device without a depth buffer (0x0041984D): the snow could not be held to
         * the faces it belongs on. */
        if (!floor_state.warned_depth) {
            floor_state.warned_depth = true;
            log_warning("the world is drawn without a depth buffer (state %08X), so floors get "
                        "no snow", (unsigned)world);
        }
    } else if (!floor_state.failed && world_draw_ready()) {
        draw_lists(world);
    }
    clear_lists();
}

static void append_face(const world_tl_vertex_t *vertices, uint32_t count, float cover,
                        uint32_t list_index)
{
    floor_list_t *list = &floor_state.lists[list_index];
    uint32_t      i;

    if (list->count + 3u * (count - 2u) > LIST_VERTICES) {
        flush_lists();
    }
    for (i = 1; i + 1u < count; ++i) {
        const world_tl_vertex_t *corner[3] = { &vertices[0], &vertices[i],
                                               &vertices[i + 1u] };
        uint32_t                 k;

        for (k = 0; k < 3u; ++k) {
            world_tl_vertex_t *out = &list->vertices[list->count++];

            *out         = *corner[k];
            out->diffuse = world_draw_colour(snow_floor_tint(corner[k]->diffuse, cover));
            out->tu      = 0.0f;
            out->tv      = 0.0f;
        }
    }
}

/* How much snow the face carries, or 0. */
static float face_cover(const uint8_t *poly)
{
    uint8_t  record[POLY_READ_SIZE];
    uint16_t render;
    uint16_t first;
    int16_t  material;
    float    normal[3];
    float    corner[3];
    float    covered;

    /* One probe of the level's set of covered floors before anything is read. */
    if (snow_cover_floor_covered(poly)) {
        ++floor_state.sheltered;
        return 0.0f;
    }
    if (!memory_try_read((uintptr_t)poly, record, sizeof record)) {
        return 0.0f;
    }
    memcpy(&render, &record[POLY_RENDER_FLAGS], sizeof render);
    if ((record[POLY_DRAW_FLAGS] & DRAW_UNLIT) != 0u ||
        (record[POLY_LINK_BITS] & LINK_MOVER) != 0u ||
        (record[POLY_REGION] & REGION_WAVE_OR_HALO) != 0u ||
        (render & (RENDER_UV_ANIMATED | RENDER_NO_FACING)) != 0u) {
        return 0.0f;
    }
    memcpy(normal, &record[POLY_NORMAL], sizeof normal);
    memcpy(&first, &record[POLY_FIRST_VERTEX], sizeof first);
    if (!memory_try_read(floor_state.vertices + (uintptr_t)first * WORLD_VERTEX_STRIDE, corner,
                         sizeof corner)) {
        return 0.0f;
    }
    covered = snow_floor_cover(snow_face_up(normal, corner, floor_state.eye),
                               floor_state.strength);
    memcpy(&material, &record[POLY_MATERIAL], sizeof material);
    if (covered > 0.0f && snow_cutout_is(material)) {
        ++floor_state.cutouts;
        return 0.0f;
    }
    return covered;
}

/* The redirected call. The engine's draw goes first, as it always did. The shadow read before it
 * is the state the engine applied for this face a few instructions earlier (0x0041B967), fog
 * bit included. */
static int32_t __cdecl floor_face(const world_tl_vertex_t *vertices, int32_t count, int32_t clip,
                                  const uint8_t *poly, uintptr_t from)
{
    uint32_t state;
    int32_t  result;
    float    cover;

    if (!floor_state.drawing) {
        return floor_state.original(vertices, count, clip);
    }
    state  = *world_draw_layer()->state_shadow;
    result = floor_state.original(vertices, count, clip);
    if (from != floor_state.expected_return || count < 3 || poly == NULL || vertices == NULL) {
        return result;
    }
    if ((uint32_t)count > FACE_MOST_VERTICES) {
        if (!floor_state.warned_size) {
            floor_state.warned_size = true;
            log_warning("a world face arrived with %d vertices, more than the engine's buffer "
                        "holds; it gets no snow, and the reading of this call is suspect",
                        (int)count);
        }
        return result;
    }
    cover = face_cover(poly);
    if (cover > 0.0f) {
        append_face(vertices, (uint32_t)count, cover,
                    ((state & WORLD_STATE_FOG) != 0u) ? LIST_FOGGED : LIST_PLAIN);
        ++floor_state.faces;
    }
    return result;
}

/* NAKED, standing in for the `call drawNGon` at 0x0041B99D. On entry [esp] is the return address
 * and [esp+4], [esp+8], [esp+0xC] the three arguments; ebx holds the face record. The x87 stack
 * is empty at a call in compiled code, so floor_face may use it. The return address is passed
 * twice: once to return to, once as an argument floor_face checks. */
static __declspec(naked) void face_thunk(void)
{
    __asm {
        push dword ptr [esp]            /* where the call returns to */
        push ebx                        /* the face record */
        push dword ptr [esp + 0x14]     /* clip */
        push dword ptr [esp + 0x14]     /* count */
        push dword ptr [esp + 0x14]     /* vertices */
        call floor_face
        add  esp, 0x14
        ret
    }
}

const void *snow_floor_prepare(const snow_engine_t *engine)
{
    floor_state.engine          = engine;
    floor_state.original        = (draw_ngon_fn_t)engine->face_target;
    floor_state.expected_return = engine->face_call + 5u;
    return (const void *)face_thunk;
}

void snow_floor_activate(void)
{
    floor_state.active = true;
}

void snow_floor_begin(const void *world, const snow_frame_t *frame)
{
    uint32_t vertices = 0;

    floor_state.drawing = false;
    if (!floor_state.active || floor_state.failed || world == NULL) {
        return;
    }
    floor_state.strength = snow_mode_floor_cover() *
                           snow_settle_floor_factor(snow_mode_settle());
    if (!(floor_state.strength > 0.0f) ||
        !memory_try_read((uintptr_t)world + WORLD_VERTICES, &vertices, sizeof vertices) ||
        vertices == 0u) {
        return;
    }
    memcpy(floor_state.eye, frame->eye, sizeof floor_state.eye);
    floor_state.vertices     = (uintptr_t)vertices;
    floor_state.faces        = 0u;
    floor_state.sheltered    = 0u;
    floor_state.cutouts      = 0u;
    floor_state.flushes      = 0u;
    floor_state.triangles[0] = 0u;
    floor_state.triangles[1] = 0u;
    snow_cutout_begin((uintptr_t)world, snow_settle_levels());
    clear_lists();
    floor_state.drawing = true;
}

void snow_floor_end(void)
{
    if (!floor_state.drawing) {
        return;
    }
    flush_lists();
    floor_state.drawing = false;
    if (!floor_state.reported && floor_state.faces > 0u) {
        floor_state.reported = true;
        log_info("snow on the floors: the first frame laid it on %u faces, %u triangles under "
                 "fog and %u without, in %u draws; %u faces under a roof and %u with "
                 "holes in their picture stayed bare",
                 (unsigned)floor_state.faces, (unsigned)floor_state.triangles[LIST_FOGGED],
                 (unsigned)floor_state.triangles[LIST_PLAIN], (unsigned)floor_state.flushes,
                 (unsigned)floor_state.sheltered, (unsigned)floor_state.cutouts);
    }
}

void snow_floor_reset_report(void)
{
    floor_state.reported = false;
}
