/* sky_texture.c: see sky_texture.h. */
#include "sky_texture.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/screen_fill.h"
#include "common/signature.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* --- 0x00488730, the engine's one texture creation path -------------------------------------- *
 *
 *   00488730  55 8B EC                push ebp / mov ebp,esp
 *   00488733  81 EC 20 01 00 00       sub esp,0x120       the surface descriptions
 *   00488739  53 56                   push ebx / push esi
 *   0048873B  8B 75 08                mov esi,[ebp+8]     the source buffer
 *   0048873E  B9 01 00 00 00 33 D2 57 the width and height clamp's own constants
 */
static const uint8_t SIG_ADD_TEXTURE[] = {
    0x55, 0x8B, 0xEC,
    0x81, 0xEC, 0x20, 0x01, 0x00, 0x00,
    0x53, 0x56,
    0x8B, 0x75, 0x08,
    0xB9, 0x01, 0x00, 0x00, 0x00,
    0x33, 0xD2,
    0x57
};

/* --- 0x00488510, the texture bind, which caches the last record it was given. ------------- */
static const uint8_t SIG_BIND_TEXTURE[] = {
    0x56,
    0x8B, 0x74, 0x24, 0x08,
    0x85, 0xF6,
    0x74, 0x10,
    0x8B, 0x86, 0xD4, 0x00, 0x00, 0x00,              /* the record's own loaded flag */
    0x85, 0xC0,
    0x75, 0x02,
    0x33, 0xF6
};

/* --- 0x00487C20, the bind cache invalidated. Two cells zeroed, a generation counter stepped. */
static const uint8_t SIG_RESET_BIND[] = {
    0x33, 0xC0,
    0xA3, 0x00, 0x00, 0x00, 0x00,
    0xA3, 0x00, 0x00, 0x00, 0x00,
    0xA1, 0x00, 0x00, 0x00, 0x00,
    0x40,
    0xA3, 0x00, 0x00, 0x00, 0x00,
    0xB8
};
static const uint8_t MSK_RESET_BIND[] = {
    0xFF, 0xFF,
    0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF,
    0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF
};

/* --- 0x004890F0, a record dropped from the cache, 118 bytes. It walks the cache's own list and
 * drops the record only when it finds it there, so the walk is the membership test: a record the
 * engine already let go of (every record is let go of when the device closes) answers 0 and is
 * left alone. It releases the record's two interfaces, clears its loaded word and unlinks it.
 *
 *   8B 15 <count cell>      mov edx,[how many records are linked]
 *   53 33 DB 33 C0 56
 *   8B 35 <head cell>       mov esi,[the first record]
 *   3B D3 57 7E 59
 *   8B 7C 24 10             mov edi,[esp+0x10]   the one argument, after three pushes: cdecl
 *   8B 8E E8 00 00 00       mov ecx,[esi+0xE8]   the next record
 *   3B F7                   is this the one
 *
 * A record of ours is linked into that list by the creation path itself, so it is never simply
 * freed: the engine would walk freed memory the next time it walked the list. */
static const uint8_t SIG_EVICT[] = {
    0x8B, 0x15, 0x00, 0x00, 0x00, 0x00,
    0x53, 0x33, 0xDB, 0x33, 0xC0, 0x56,
    0x8B, 0x35, 0x00, 0x00, 0x00, 0x00,
    0x3B, 0xD3, 0x57, 0x7E, 0x59,
    0x8B, 0x7C, 0x24, 0x10,
    0x8B, 0x8E, 0xE8, 0x00, 0x00, 0x00,
    0x3B, 0xF7
};
static const uint8_t MSK_EVICT[] = {
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF
};
_Static_assert(sizeof SIG_EVICT == sizeof MSK_EVICT,
               "the cache drop pattern and its mask are different lengths");

/* --- 0x00488A22, inside the same creation path: the cell holding the format record the device
 * chose for a picture with no alpha. Read out of the image, so a device that picks 555 and one
 * that picks 565 are both packed correctly. */
static const uint8_t SIG_RGB_FORMAT[] = {
    0x8B, 0x15, 0x00, 0x00, 0x00, 0x00,              /* mov edx,[the chosen RGB format]  */
    0x8D, 0x45, 0xA4,
    0x83, 0xC2, 0x38,
    0xC7, 0x45, 0x14, 0x20
};
static const uint8_t MSK_RGB_FORMAT[] = {
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF
};
#define OFFSET_RGB_FORMAT 2u

/* --- 0x00419660, the engine's own filled shape, byte-identical to the pattern dev_overlay and
 * fmv_player resolve it by. common/screen_fill.c reads the three engine calls out of its body and
 * submits vertices of its own through them, which is how every DLL here puts triangles into the
 * engine's frame. Looked for the way a detoured site is, since render_guard replaces the routine
 * whole on the installs that carry it. */
static const uint8_t SIG_DRAW_QUAD[] = {
    0x81, 0xEC, 0x84, 0x00, 0x00, 0x00,              /* sub esp,0x84              */
    0xD9, 0x84, 0x24, 0x90, 0x00, 0x00, 0x00,        /* fld dword [esp+0x90]      */
    0xD8, 0x25, 0x00, 0x00, 0x00, 0x00               /* fsub the pixel snap       */
};
static const uint8_t MSK_DRAW_QUAD[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00
};
_Static_assert(sizeof SIG_DRAW_QUAD == sizeof MSK_DRAW_QUAD,
               "the filled shape pattern and its mask are different lengths");
#define DRAW_QUAD_PROLOGUE 6u

/* The engine's own colour description, the fourteen words this module reads to pack a texel. */
typedef struct engine_colour_format {
    int32_t  colour_mode;      /* 0 palettised, 1 opaque RGB, 2 RGB with alpha */
    int32_t  bpp;
    uint32_t red_bits;
    uint32_t green_bits;
    uint32_t blue_bits;
    int32_t  red_shift;
    int32_t  green_shift;
    int32_t  blue_shift;
    int32_t  red_narrow;
    int32_t  green_narrow;
    int32_t  blue_narrow;
    uint32_t alpha_bits;
    int32_t  alpha_shift;
    int32_t  alpha_narrow;
} engine_colour_format_t;

/* The engine's own source buffer. Only the fields its uploader reads are named; a buffer of kind
 * 0 is plain memory, and the engine's lock on one counts the lock and touches nothing else. */
typedef struct engine_vbuffer {
    int32_t                kind;
    int32_t                lock_count;
    int32_t                in_video_memory;
    int32_t                width;
    int32_t                height;
    int32_t                size_bytes;
    int32_t                pitch_bytes;
    int32_t                pitch_pixels;
    engine_colour_format_t colour;
    uint8_t               *palette;
    uint8_t               *pixels;
    uint32_t               colour_key;
} engine_vbuffer_t;
_Static_assert(sizeof(engine_vbuffer_t) == 0x64, "the engine's source buffer is 0x64 bytes");

/* The cache record the uploader fills. Its size is what this module has to allocate; nothing in
 * here reads a field of it, the engine does. */
#define ENGINE_TEXTURE_BYTES 0xECu

/* The record's loaded word, the one the bind above tests (8B 86 D4 00 00 00). The creation path
 * sets it, and the device closing clears it in every record at once; a record whose word is clear
 * is bound as no texture at all, which on the sky is a face drawn plain white. */
#define ENGINE_TEXTURE_LOADED 0xD4u
_Static_assert(ENGINE_TEXTURE_LOADED + sizeof(int32_t) <= ENGINE_TEXTURE_BYTES,
               "the loaded word lies inside the record");

typedef int32_t(__cdecl *add_texture_fn_t)(void *source, void *cache, int32_t want_alpha,
                                           int32_t mip_level);
typedef void(__cdecl *bind_texture_fn_t)(void *texture);
typedef void(__cdecl *reset_bind_fn_t)(void);
typedef int32_t(__cdecl *evict_fn_t)(void *texture);

static struct {
    add_texture_fn_t              add;
    bind_texture_fn_t             bind;
    reset_bind_fn_t               reset;
    evict_fn_t                    evict;      /* NULL when it did not resolve: nothing is freed */
    bool                          leak_said;
    const volatile uint32_t      *format_cell;
    bool                          resolved;
    bool                          bound;
} tex;

bool sky_texture_resolve(void)
{
    uintptr_t add;
    uintptr_t bind;
    uintptr_t reset;
    uintptr_t format_site;
    uintptr_t quad;
    uint32_t  cell = 0;
    uint8_t   mask[sizeof SIG_ADD_TEXTURE];

    if (tex.resolved) {
        return true;
    }
    memset(mask, 0xFF, sizeof mask);
    add = signature_find_unique(SIG_ADD_TEXTURE, mask, sizeof SIG_ADD_TEXTURE);
    bind = signature_find_unique(SIG_BIND_TEXTURE, mask, sizeof SIG_BIND_TEXTURE);
    reset = signature_find_unique(SIG_RESET_BIND, MSK_RESET_BIND, sizeof SIG_RESET_BIND);
    format_site = signature_find_unique(SIG_RGB_FORMAT, MSK_RGB_FORMAT, sizeof SIG_RGB_FORMAT);
    if (add == 0 || bind == 0 || reset == 0 || format_site == 0 ||
        !memory_read_u32(format_site + OFFSET_RGB_FORMAT, &cell) ||
        !memory_is_inside_image(cell, sizeof(uint32_t))) {
        log_warning("the engine's texture calls did not resolve, the sky is drawn in its "
                    "colours alone");
        return false;
    }
    quad = signature_find_detour_target(SIG_DRAW_QUAD, MSK_DRAW_QUAD, sizeof SIG_DRAW_QUAD,
                                        DRAW_QUAD_PROLOGUE);
    if (quad == 0) {
        log_warning("the engine's own filled-shape drawer did not resolve, so there is nothing to "
                    "hand triangles to");
        return false;
    }
    if (!screen_fill_resolve(quad)) {
        log_warning("the filled shape's own calls did not read as expected, so a sky may not draw "
                    "on every card");
    }
    tex.add = (add_texture_fn_t)add;
    tex.bind = (bind_texture_fn_t)bind;
    tex.reset = (reset_bind_fn_t)reset;
    tex.format_cell = (const volatile uint32_t *)(uintptr_t)cell;
    tex.evict = (evict_fn_t)signature_find_unique(SIG_EVICT, MSK_EVICT, sizeof SIG_EVICT);
    if (tex.evict == NULL) {
        log_warning("the engine's cache drop did not resolve, so a sky replaced while the game "
                    "runs keeps its old pictures in memory until the game is closed");
    }
    tex.resolved = true;
    log_info("pictures go through the engine's own texture path at %08X, bound at %08X and let go "
             "at %08X, in the format the device chose at %08X, and are drawn through the filled "
             "shape at %08X", (unsigned)add, (unsigned)bind, (unsigned)reset, (unsigned)cell,
             (unsigned)quad);
    return true;
}

bool sky_texture_available(void)
{
    return tex.resolved;
}

/* One channel of a colour packed the way the device asks for it: narrowed to the bits it has, then
 * moved to where they sit. */
static uint32_t pack_channel(uint32_t value, int32_t narrow, int32_t shift)
{
    return (uint32_t)((value >> (narrow & 31)) << (shift & 31));
}

sky_cube_texture_t sky_texture_upload(const uint32_t *pixels, uint32_t width, uint32_t height,
                                      const char *name)
{
    engine_colour_format_t format;
    engine_vbuffer_t       source;
    uint16_t              *texels;
    void                  *record;
    uint32_t               count;
    uint32_t               i;

    if (!tex.resolved || pixels == NULL || width == 0u || height == 0u) {
        return NULL;
    }
    if (!memory_try_read((uintptr_t)*tex.format_cell, &format, sizeof format)) {
        log_warning("the device's own colour format could not be read, %s is not "
                    "uploaded", name);
        return NULL;
    }
    if (format.bpp != 16) {
        log_warning("the device's textures are %d bits a texel and this path packs "
                    "sixteen, %s is not uploaded", (int)format.bpp, name);
        return NULL;
    }
    count = width * height;
    texels = (uint16_t *)calloc(count, sizeof(uint16_t));
    record = calloc(1u, ENGINE_TEXTURE_BYTES);
    if (texels == NULL || record == NULL) {
        free(texels);
        free(record);
        return NULL;
    }
    for (i = 0; i < count; ++i) {
        uint32_t argb = pixels[i];

        texels[i] = (uint16_t)(pack_channel((argb >> 16) & 0xFFu, format.red_narrow,
                                            format.red_shift) |
                               pack_channel((argb >> 8) & 0xFFu, format.green_narrow,
                                            format.green_shift) |
                               pack_channel(argb & 0xFFu, format.blue_narrow, format.blue_shift));
    }

    memset(&source, 0, sizeof source);
    source.kind = 0;                  /* plain memory: the engine's lock only counts itself */
    source.width = (int32_t)width;
    source.height = (int32_t)height;
    source.size_bytes = (int32_t)(count * sizeof(uint16_t));
    source.pitch_bytes = (int32_t)(width * sizeof(uint16_t));
    source.pitch_pixels = (int32_t)width;
    source.colour = format;
    source.colour.colour_mode = 1;    /* opaque RGB: the uploader copies the rows as they are */
    source.pixels = (uint8_t *)texels;

    if (tex.add(&source, record, 0, 0) == 0) {
        log_warning("the engine refused the picture %s at %u by %u", name,
                    (unsigned)width, (unsigned)height);
        free(texels);
        free(record);
        return NULL;
    }
    free(texels);                     /* the engine has its own copy on the device by now */
    log_info("%s uploaded at %u by %u", name, (unsigned)width, (unsigned)height);
    return record;
}

bool sky_texture_draw(const sky_view_t *view, const sky_corner_t *corners, uint32_t count,
                      sky_cube_texture_t texture)
{
    screen_vertex_t screen[SKY_CUBE_CLIPPED_MAX];
    uint32_t        i;

    if (view == NULL || corners == NULL || count < 3u) {
        return false;
    }
    if (count > SCREEN_FILL_FAN_MAX) {
        count = SCREEN_FILL_FAN_MAX;
    }
    if (count > SKY_CUBE_CLIPPED_MAX) {
        count = SKY_CUBE_CLIPPED_MAX;
    }
    for (i = 0; i < count; ++i) {
        sky_camera_project(view, corners[i].at, &screen[i].x, &screen[i].y, &screen[i].rhw);
        screen[i].z = 0.0f;           /* the pass writes no depth; the world draws over it */
        screen[i].colour = 0xFFFFFFFFu;   /* the picture arrives as it was painted */
        screen[i].specular = 0u;
        screen[i].u = corners[i].u;
        screen[i].v = corners[i].v;
    }
    if (texture != NULL && tex.resolved) {
        tex.bound = true;
    }
    return screen_fill_fan(screen, count, texture);
}

void sky_texture_release_binding(void)
{
    if (tex.bound && tex.resolved) {
        tex.reset();
        tex.bound = false;
    }
}

bool sky_texture_is_loaded(sky_cube_texture_t texture)
{
    const uint8_t *record = (const uint8_t *)texture;
    int32_t        loaded = 0;

    if (record == NULL) {
        return false;
    }
    memcpy(&loaded, record + ENGINE_TEXTURE_LOADED, sizeof loaded);
    return loaded != 0;
}

void sky_texture_release(sky_cube_texture_t texture)
{
    if (texture == NULL) {
        return;
    }
    if (tex.evict == NULL) {
        if (!tex.leak_said) {
            log_info("a sky picture is let go of without the engine's cache drop, so its memory "
                     "is kept rather than freed while the engine may still hold it");
            tex.leak_said = true;
        }
        return;
    }
    (void)tex.evict(texture);   /* 0 when the engine had already let go of it; either way unlinked */
    free(texture);
}
