/* screen_fill.h: a flat filled rectangle in screen pixels, drawn through the engine's own
 * renderer with vertices every driver draws.
 *
 * The engine has one routine for an untextured quad on the screen (0x00419660: the fade veil,
 * the letterbox bars, the menu backdrop panels), and two DLLs draw through it, the developer
 * panel for every one of its fills and the movie player for its post-movie curtain. It writes
 * every vertex with rhw = 0 and, on a 16-bit depth buffer, z = 1.0, the far plane. NVIDIA and
 * AMD draw that. An Intel UHD laptop drew neither the panel's fills nor the curtain, the text and
 * the pointer beside them still there: a quad at the far plane loses a LESS depth test against a
 * cleared buffer, and a zero rhw is a division the driver may drop the primitive over.
 *
 * The routine's immediate arm is three engine calls around a four-vertex array: the render state
 * word, no texture, a triangle fan of transformed vertices. This reads those three targets out
 * of the routine's own body and makes the same calls with vertices of its own, z 0 and rhw 1,
 * the values Direct3D defines for a transformed vertex. The edges snap as the routine snaps
 * them. When the arm does not read as expected the routine itself is called, as before.
 */
#ifndef COMMON_SCREEN_FILL_H
#define COMMON_SCREEN_FILL_H

#include <stdbool.h>
#include <stdint.h>

/* One vertex as Direct3D lays a transformed one out, the 32 bytes the engine's own fan call
 * takes. Screen coordinates in pixels, `rhw` the reciprocal of the camera-space depth (1 for a
 * flat fill), `colour` packed the way the engine packs one. */
typedef struct screen_vertex {
    float    x;
    float    y;
    float    z;
    float    rhw;
    uint32_t colour;
    uint32_t specular;
    float    u;
    float    v;
} screen_vertex_t;

/* `quad_routine` is the resolved entry of the engine's filled-shape routine. Returns true when
 * the fills will be drawn with this module's own vertices, false when they fall back to the
 * routine; either way screen_fill() draws afterwards. */
bool screen_fill_resolve(uintptr_t quad_routine);

/* A filled rectangle from (x0, y0) to (x1, y1) in screen pixels, `argb` packed as the engine
 * packs a colour, drawn there and then. Nothing is drawn before screen_fill_resolve(). */
void screen_fill(float x0, float y0, float x1, float y1, uint32_t argb);

/* One triangle fan of vertices a caller built itself, through the same three engine calls. For a
 * caller that has its own geometry and its own projection: the rectangle above is the common case
 * of it. `count` is 3 to SCREEN_FILL_FAN_MAX. `texture` is a cache record of the engine's own, or
 * NULL for a flat fan; a caller that binds one is responsible for putting the engine's binding
 * back afterwards, since the engine's bind remembers the last record it was given. False when the
 * routine's own calls were never read, since the rectangle fallback cannot draw an arbitrary
 * shape. */
#define SCREEN_FILL_FAN_MAX 16u
bool screen_fill_fan(const screen_vertex_t *vertices, uint32_t count, const void *texture);

#endif /* COMMON_SCREEN_FILL_H */
