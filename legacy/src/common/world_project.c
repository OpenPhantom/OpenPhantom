/* world_project.c: see world_project.h.
 *
 * Both patterns below were counted against the retail image and match exactly once; the address
 * quoted with each is where it matched there. Absolute operands are masked and read back, and
 * every cell read out of an operand is held to lie inside the image.
 */
#include "world_project.h"

#include "memory.h"
#include "numeric.h"
#include "signature.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#define X 0x00   /* a masked byte in the patterns below */

/* --- 0x0041AF4E  bapvrt_projectVertex, the screen position and the vertex fog ------------------
 *   8B 4D 08 8B 55 0C D9 05 <focal> D8 71 04 D9 01 D8 C9            (+0x08)
 *   D8 05 <centre x> D9 5A 10 D8 49 08 D9 E0                         (+0x15)
 *   D8 05 <centre y> D9 5A 14 C7 42 08 00 00 00 FF                   (+0x23)
 *   83 3D <vertex fog> 00 74 4B                                      (+0x33)
 *   D9 05 <near> D8 59 04 DF E0 F6 C4 01 74 3B C7 42 08 00 00 00 00  (+0x3C)
 *   D9 05 <far> D8 59 04 DF E0 F6 C4 01 75 24                        (+0x53)
 *   D9 41 04 D8 25 <near> D8 35 <span> D8 0D <peak> D9 E0             (+0x66, +0x6C, +0x72)
 *   D8 05 <peak> DB 5A 08 C1 62 08 18                                (+0x7A) */
static const uint8_t SIG_PROJECT_SCREEN[] = {
    0x8B, 0x4D, 0x08, 0x8B, 0x55, 0x0C, 0xD9, 0x05, X, X, X, X, 0xD8, 0x71, 0x04, 0xD9, 0x01,
    0xD8, 0xC9, 0xD8, 0x05, X, X, X, X, 0xD9, 0x5A, 0x10, 0xD8, 0x49, 0x08, 0xD9, 0xE0,
    0xD8, 0x05, X, X, X, X, 0xD9, 0x5A, 0x14, 0xC7, 0x42, 0x08, 0x00, 0x00, 0x00, 0xFF,
    0x83, 0x3D, X, X, X, X, 0x00, 0x74, 0x4B,
    0xD9, 0x05, X, X, X, X, 0xD8, 0x59, 0x04, 0xDF, 0xE0, 0xF6, 0xC4, 0x01, 0x74, 0x3B,
    0xC7, 0x42, 0x08, 0x00, 0x00, 0x00, 0x00,
    0xD9, 0x05, X, X, X, X, 0xD8, 0x59, 0x04, 0xDF, 0xE0, 0xF6, 0xC4, 0x01, 0x75, 0x24,
    0xD9, 0x41, 0x04, 0xD8, 0x25, X, X, X, X, 0xD8, 0x35, X, X, X, X, 0xD8, 0x0D, X, X, X, X,
    0xD9, 0xE0, 0xD8, 0x05, X, X, X, X, 0xDB, 0x5A, 0x08, 0xC1, 0x62, 0x08, 0x18
};
static const uint8_t MSK_PROJECT_SCREEN[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
#define PROJECT_FOCAL     0x08u
#define PROJECT_CENTRE_X  0x15u
#define PROJECT_CENTRE_Y  0x23u
#define PROJECT_FOG_ON    0x33u
#define PROJECT_FOG_NEAR  0x3Cu
#define PROJECT_FOG_FAR   0x53u
#define PROJECT_NEAR_AGAIN 0x66u
#define PROJECT_FOG_SPAN  0x6Cu
#define PROJECT_FOG_PEAK  0x72u
#define PROJECT_PEAK_AGAIN 0x7Au

/* --- 0x0041AFD3  bapvrt_projectVertex, the clip rectangle and the depth word -------------------
 *   83 3D <cell> 00 74 64 D9 41 04 D9 42 14 D9 42 10 C6 02 00
 *   D8 15 <left>   DF E0 F6 C4 01 74 05 80 0A 01 EB 10          (+0x17)
 *   D8 15 <right>  DF E0 F6 C4 41 75 03 80 0A 02 DD D8          (+0x29)
 *   D8 15 <top>    DF E0 F6 C4 01 74 05 80 0A 08 EB 10          (+0x3B)
 *   D8 15 <bottom> DF E0 F6 C4 41 75 03 80 0A 04 DD D8          (+0x4D)
 *   D8 1D <near>   DF E0 F6 C4 01 74 03 80 0A 10
 *   D9 E8 D8 71 04 D9 52 18 D8 0D <z scale>                     (+0x77)
 *   83 3D <compare> 10 74 09                                    (+0x7D)
 * The compare cell is 0x10 (D3DCMP_GREATER, nearer is a larger z) when the device offers it and
 * 2 (LESS) otherwise, chosen at 0x00487672; the deferred flush at 0x00488000 sets it to 0x40
 * (GREATEREQUAL) or 8 (LESSEQUAL) while it draws, and the state applier maps it at 0x0048AAF9. */
static const uint8_t SIG_PROJECT_CLIP[] = {
    0x83, 0x3D, X, X, X, X, 0x00, 0x74, 0x64, 0xD9, 0x41, 0x04, 0xD9, 0x42, 0x14, 0xD9, 0x42,
    0x10, 0xC6, 0x02, 0x00,
    0xD8, 0x15, X, X, X, X, 0xDF, 0xE0, 0xF6, 0xC4, 0x01, 0x74, 0x05, 0x80, 0x0A, 0x01, 0xEB, 0x10,
    0xD8, 0x15, X, X, X, X, 0xDF, 0xE0, 0xF6, 0xC4, 0x41, 0x75, 0x03, 0x80, 0x0A, 0x02, 0xDD, 0xD8,
    0xD8, 0x15, X, X, X, X, 0xDF, 0xE0, 0xF6, 0xC4, 0x01, 0x74, 0x05, 0x80, 0x0A, 0x08, 0xEB, 0x10,
    0xD8, 0x15, X, X, X, X, 0xDF, 0xE0, 0xF6, 0xC4, 0x41, 0x75, 0x03, 0x80, 0x0A, 0x04, 0xDD, 0xD8,
    0xD8, 0x1D, X, X, X, X, 0xDF, 0xE0, 0xF6, 0xC4, 0x01, 0x74, 0x03, 0x80, 0x0A, 0x10,
    0xD9, 0xE8, 0xD8, 0x71, 0x04, 0xD9, 0x52, 0x18, 0xD8, 0x0D, X, X, X, X,
    0x83, 0x3D, X, X, X, X, 0x10, 0x74, 0x09
};
static const uint8_t MSK_PROJECT_CLIP[] = {
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0,
    0xFF, 0xFF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF
};
#define CLIP_LEFT     0x17u
#define CLIP_RIGHT    0x29u
#define CLIP_TOP      0x3Bu
#define CLIP_BOTTOM   0x4Du
#define CLIP_Z_SCALE  0x77u
#define CLIP_COMPARE  0x7Du

#undef X

_Static_assert(sizeof SIG_PROJECT_SCREEN == 133u && sizeof MSK_PROJECT_SCREEN == 133u,
               "mask length");
_Static_assert(sizeof SIG_PROJECT_CLIP == 132u && sizeof MSK_PROJECT_CLIP == 132u,
               "mask length");

/* D3DCMP_GREATER in the compare cell, the test at 0x0041B04E. */
#define COMPARE_GREATER 0x10u

enum {
    SITE_PROJECT_SCREEN,
    SITE_PROJECT_CLIP,
    SITE_COUNT
};

static signature_t sites[SITE_COUNT] = {
    SIGNATURE_ENTRY_MASKED("projection", SIG_PROJECT_SCREEN, MSK_PROJECT_SCREEN),
    SIGNATURE_ENTRY_MASKED("projection clip", SIG_PROJECT_CLIP, MSK_PROJECT_CLIP)
};

static struct {
    bool               tried;
    bool               resolved;
    world_projection_t cells;
} project;

/* The engine cell an operand names, or 0 when the site did not resolve or the cell is not
 * `size` bytes inside the image. */
static uintptr_t cell_at(int site, uint32_t offset, size_t size)
{
    uint32_t cell = 0;

    if (sites[site].address == 0 ||
        !memory_read_image_cell(sites[site].address + offset, size, &cell)) {
        return 0;
    }
    return (uintptr_t)cell;
}

static const volatile float *float_cell(int site, uint32_t offset)
{
    return (const volatile float *)cell_at(site, offset, sizeof(float));
}

static void read_cells(world_projection_t *out)
{
    out->focal       = float_cell(SITE_PROJECT_SCREEN, PROJECT_FOCAL);
    out->centre_x    = float_cell(SITE_PROJECT_SCREEN, PROJECT_CENTRE_X);
    out->centre_y    = float_cell(SITE_PROJECT_SCREEN, PROJECT_CENTRE_Y);
    out->vertex_fog  = (const volatile int32_t *)cell_at(SITE_PROJECT_SCREEN, PROJECT_FOG_ON, 4);
    out->fog_near    = float_cell(SITE_PROJECT_SCREEN, PROJECT_FOG_NEAR);
    out->fog_far     = float_cell(SITE_PROJECT_SCREEN, PROJECT_FOG_FAR);
    out->fog_span    = float_cell(SITE_PROJECT_SCREEN, PROJECT_FOG_SPAN);
    out->fog_peak    = float_cell(SITE_PROJECT_SCREEN, PROJECT_FOG_PEAK);
    out->clip_left   = float_cell(SITE_PROJECT_CLIP, CLIP_LEFT);
    out->clip_right  = float_cell(SITE_PROJECT_CLIP, CLIP_RIGHT);
    out->clip_top    = float_cell(SITE_PROJECT_CLIP, CLIP_TOP);
    out->clip_bottom = float_cell(SITE_PROJECT_CLIP, CLIP_BOTTOM);
    out->z_scale     = float_cell(SITE_PROJECT_CLIP, CLIP_Z_SCALE);
    out->z_compare   = (volatile uint32_t *)cell_at(SITE_PROJECT_CLIP, CLIP_COMPARE, 4);
    out->fog_agrees  = out->fog_near == float_cell(SITE_PROJECT_SCREEN, PROJECT_NEAR_AGAIN) &&
                       out->fog_peak == float_cell(SITE_PROJECT_SCREEN, PROJECT_PEAK_AGAIN);
}

bool world_project_resolve(void)
{
    const world_projection_t *c = &project.cells;

    if (!project.tried) {
        project.tried = true;
        (void)signature_resolve_table(sites, SITE_COUNT);
        read_cells(&project.cells);
        project.resolved = c->fog_agrees && c->focal != NULL && c->centre_x != NULL &&
                           c->centre_y != NULL && c->vertex_fog != NULL && c->fog_near != NULL &&
                           c->fog_far != NULL && c->fog_span != NULL && c->fog_peak != NULL &&
                           c->clip_left != NULL && c->clip_right != NULL &&
                           c->clip_top != NULL && c->clip_bottom != NULL &&
                           c->z_scale != NULL && c->z_compare != NULL;
    }
    return project.resolved;
}

const world_projection_t *world_project_cells(void)
{
    return &project.cells;
}

bool world_project_read(world_view_t *view)
{
    const world_projection_t *c = &project.cells;

    if (!project.resolved) {
        return false;
    }
    view->focal       = *c->focal;
    view->centre_x    = *c->centre_x;
    view->centre_y    = *c->centre_y;
    view->z_scale     = *c->z_scale;
    view->z_greater   = (*c->z_compare == COMPARE_GREATER);
    view->vertex_fog  = (*c->vertex_fog != 0);
    view->fog_near    = *c->fog_near;
    view->fog_far     = *c->fog_far;
    view->fog_span    = *c->fog_span;
    view->fog_peak    = *c->fog_peak;
    view->clip_left   = *c->clip_left;
    view->clip_top    = *c->clip_top;
    view->clip_right  = *c->clip_right;
    view->clip_bottom = *c->clip_bottom;
    return true;
}

/* mat34_transform at 0x0047E34D: out[i] = m[i]*x + m[3+i]*y + m[6+i]*z + m[9+i]. */
void world_to_camera(const float m[12], const float point[3], float out[3])
{
    int i;

    for (i = 0; i < 3; ++i) {
        out[i] = m[i] * point[0] + m[3 + i] * point[1] + m[6 + i] * point[2] + m[9 + i];
    }
}

/* The determinant of the three columns a, b, c: a . (b x c). */
static float det3(const float a[3], const float b[3], const float c[3])
{
    return a[0] * (b[1] * c[2] - b[2] * c[1]) - b[0] * (a[1] * c[2] - a[2] * c[1]) +
           c[0] * (a[1] * b[2] - a[2] * b[1]);
}

/* The transform is out = A p + t with column j of A the three floats at m[3j], so the eye is the
 * solution of A e = -t, found by Cramer's rule. That holds for any invertible A and needs no
 * assumption about whether the engine keeps it a pure rotation. */
bool world_eye_from_view(const float m[12], float eye[3])
{
    const float *c0 = &m[0];
    const float *c1 = &m[3];
    const float *c2 = &m[6];
    float        b[3];
    float        det;
    int          i;

    for (i = 0; i < 12; ++i) {
        if (!numeric_is_finite(m[i])) {
            return false;
        }
    }
    b[0] = -m[9];
    b[1] = -m[10];
    b[2] = -m[11];
    det = det3(c0, c1, c2);
    if (!(fabsf(det) > 1e-9f) || !numeric_is_finite(det)) {
        return false;
    }
    eye[0] = det3(b, c1, c2) / det;
    eye[1] = det3(c0, b, c2) / det;
    eye[2] = det3(c0, c1, b) / det;
    return numeric_is_finite(eye[0]) && numeric_is_finite(eye[1]) && numeric_is_finite(eye[2]);
}

/* 0x0041AF30: a point is refused unless its depth is above zero (0x0041AF36 against the 0.0 at
 * 0x004A81A8). sx = cx + x * (focal / d), sy = cy - z * (focal / d), rhw = 1 / d, and z is
 * zScale / d under a GREATER compare or 1 - zScale / d otherwise (0x0041B040 to 0x0041B060). */
bool world_project(const world_view_t *view, const float camera[3], world_tl_vertex_t *out)
{
    float depth = camera[1];
    float scale;
    float rhw;

    if (!(depth > 0.0f) || !numeric_is_finite(depth)) {
        return false;
    }
    scale    = view->focal / depth;
    rhw      = 1.0f / depth;
    out->sx  = view->centre_x + camera[0] * scale;
    out->sy  = view->centre_y - camera[2] * scale;
    out->rhw = rhw;
    out->sz  = view->z_greater ? view->z_scale * rhw : 1.0f - view->z_scale * rhw;
    return numeric_is_finite(out->sx) && numeric_is_finite(out->sy) &&
           numeric_is_finite(out->sz);
}

/* 0x0041AF78 to 0x0041AFCF: 0xFF000000 by default, 0 once past the near end, then the ramp
 * peak - (d - near) / span * peak, rounded into the top byte, unless d is beyond the far end. */
uint32_t world_fog_specular(const world_view_t *view, float depth)
{
    float level;

    if (!numeric_is_finite(depth)) {
        return 0u;
    }
    if (!view->vertex_fog || !(view->fog_near < depth)) {
        return 0xFF000000u;
    }
    if (view->fog_far < depth || !(view->fog_span > 0.0f)) {
        return 0u;
    }
    level = view->fog_peak - (depth - view->fog_near) / view->fog_span * view->fog_peak;
    level = numeric_clamp(floorf(level + 0.5f), 0.0f, 255.0f);
    return (uint32_t)level << 24;
}
