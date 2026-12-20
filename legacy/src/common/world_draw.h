/* world_draw.h: drawing a list of transformed triangles the way the engine draws its faces.
 *
 * The engine's face routine, drawNGon at 0x00487260, does three things around a fan: it copies
 * the vertices through the gamma table when gamma is on, picks the flags, and calls
 * IDirect3DDevice3::DrawPrimitive. This does the same for a triangle list, so many small pieces
 * go to the device in one call where the routine would take one call per face. Render state and
 * texture go through the engine's own applier and binder, so the engine's record of what the
 * device holds stays true.
 *
 * Every location is found by pattern once per DLL (world_draw_resolve); each DLL that links this
 * keeps its own copy of what was found.
 */
#ifndef COMMON_WORLD_DRAW_H
#define COMMON_WORLD_DRAW_H

#include <stdbool.h>
#include <stdint.h>

/* A transformed vertex as the engine hands it to DrawPrimitive with the format word 0x1C4
 * (XYZRHW, DIFFUSE, SPECULAR, TEX1), the 32 bytes drawNGon copies at 0x004872D7 (eight dwords). */
typedef struct world_tl_vertex {
    float    sx;
    float    sy;
    float    sz;
    float    rhw;
    uint32_t diffuse;     /* ARGB */
    uint32_t specular;    /* the vertex fog factor rides in the alpha byte */
    float    tu;
    float    tv;
} world_tl_vertex_t;
_Static_assert(sizeof(world_tl_vertex_t) == 32, "a transformed vertex is 32 bytes");

/* The draw flags drawNGon builds at 0x00487320: D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT,
 * plus D3DDP_DONOTCLIP for geometry wholly inside the viewport. */
#define WORLD_DRAW_CLIPPED   0x18u
#define WORLD_DRAW_UNCLIPPED 0x1Cu

/* The bits of the state word the applier at 0x00488210 acts on (it masks the change with
 * 0xFFFFFE4C at 0x00488226):
 *   0x0040   fog on (0x0048846A)
 *   0x0200   alpha blending, SRCALPHA and INVSRCALPHA while 0x70000 is clear (0x004882BF)
 *   0x0400   texture blend DECALALPHA or MODULATEALPHA; with 0x80000 clear as well the blend
 *            is MODULATE (0x00488383), which with no texture bound draws the diffuse colour
 *   0x0800   the depth test, with the function the compare cell names (0x00488416)
 *   0x1000   depth writes (0x0048844F)
 *   0x8000   set by the applier itself on every call (0x0048821B)
 *   0x100000 D3DRENDERSTATE_ZBIAS, which nothing here sets: a Direct3D 9 translation layer
 *            invents a bias for it that loses equal depths (see decal_fix). */
#define WORLD_STATE_FOG        0x00000040u
#define WORLD_STATE_BLEND      0x00000200u
#define WORLD_STATE_DECAL      0x00000400u
#define WORLD_STATE_Z_TEST     0x00000800u
#define WORLD_STATE_Z_WRITE    0x00001000u
#define WORLD_STATE_ALWAYS     0x00008000u
#define WORLD_STATE_BLEND_MODE 0x00070000u
#define WORLD_STATE_MODULATE_A 0x00080000u
#define WORLD_STATE_Z_BIAS     0x00100000u

/* DrawPrimitive's slot in the IDirect3DDevice3 table, a literal in the pattern that finds the
 * device cell (`call [edx+0x70]` at 0x00487336). */
#define WORLD_DRAW_PRIMITIVE_SLOT 0x70u

typedef uint32_t (__cdecl *world_apply_state_fn_t)(uint32_t flags);
typedef void     (__cdecl *world_bind_texture_fn_t)(void *texture);

/* Where the engine keeps its draw layer, read out of operands. */
typedef struct world_draw_layer {
    const volatile uint32_t *world_state;   /* the world's render state word */
    const volatile uint32_t *state_shadow;  /* what the state applier last applied */
    void *const volatile    *last_texture;  /* the texture record bound last */
    world_apply_state_fn_t   apply_state;   /* 0x00488210 */
    world_bind_texture_fn_t  bind_texture;  /* 0x00488510 */
    const volatile int32_t  *gamma_on;
    const uint8_t           *gamma_table;   /* 256 bytes */
    void *const volatile    *device;        /* the IDirect3DDevice3 */
    const volatile int32_t  *in_scene;
    const volatile int32_t  *max_vertices;
    uintptr_t                draw_ngon;     /* drawNGon's entry, 0x00487260 */
} world_draw_layer_t;

/* Resolves the draw layer's locations once and logs one line a site. False when any did not
 * resolve or they disagree with each other, with the reason logged; every call below is then
 * refused or answers as if nothing were drawn. Install time only; a second call answers the
 * first one's result. */
bool world_draw_resolve(void);

/* The resolved layer, or NULL before a successful resolve. */
const world_draw_layer_t *world_draw_layer(void);

/* A scene is open and a device stands. */
bool world_draw_ready(void);

/* The world's render state word, as bapvrt_submitWorld applies it (0x0041B09F). */
uint32_t world_draw_world_state(void);

/* Applies `flags` through the engine's applier and answers the word it replaced. */
uint32_t world_draw_apply_state(uint32_t flags);

/* `argb` with its colour bytes through the engine's gamma table while gamma is on, as drawNGon
 * does at 0x004872E3; the alpha byte is never touched. */
uint32_t world_draw_colour(uint32_t argb);

/* Binds no texture through the engine's binder and answers what was bound before, for
 * world_draw_rebind. */
void *world_draw_unbind(void);
void  world_draw_rebind(void *saved);

/* Draws `count` vertices as a triangle list, in as many calls as the device's limit needs.
 * False when a call failed; the first failure's HRESULT is kept for world_draw_error. */
bool    world_draw_triangles(const world_tl_vertex_t *vertices, uint32_t count, uint32_t flags);
int32_t world_draw_error(void);

#endif /* COMMON_WORLD_DRAW_H */
