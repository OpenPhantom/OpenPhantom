/* sky_camera.c: see sky_camera.h. */
#include "sky_camera.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/signature.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* --- 0x0040EF40, the current camera's cell ---------------------------------------------------- *
 *
 *   0040EF40  A1 <cell>               mov eax,[the current camera]
 *   0040EF45  8B 48 04                mov ecx,[eax+4]      its canvas
 *   0040EF48  8B 51 08                mov edx,[ecx+8]
 *   0040EF4B  89 15 <cell>            mov [a cell],edx
 *
 * One site in the image reads the camera and then its canvas in this shape, so the shape is the
 * anchor; the cell itself is read by dozens of others. */
static const uint8_t SIG_CAMERA_CELL[] = {
    0xA1, 0x00, 0x00, 0x00, 0x00,                    /* mov eax,[the camera]      */
    0x8B, 0x48, 0x04,                                /* mov ecx,[eax+4]           */
    0x8B, 0x51, 0x08,                                /* mov edx,[ecx+8]           */
    0x89, 0x15                                       /* mov [a cell],edx          */
};
static const uint8_t MSK_CAMERA_CELL[] = {
    0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF
};
_Static_assert(sizeof SIG_CAMERA_CELL == sizeof MSK_CAMERA_CELL,
               "the camera cell pattern and its mask are different lengths");
#define OFFSET_CAMERA_CELL 1u

/* The view matrix inside the camera. Four vectors of three floats: the camera's own right, look
 * and up axes, then its position. The engine's transform reads the first three as the columns of
 * the rotation, so a direction turned by it is the three dot products below. */
#define CAMERA_VIEW_MATRIX 0x08u

/* --- 0x0041AF4E, the world's own projection, inside the routine that projects one camera-space
 * point. Three absolute operands in one run of eleven instructions:
 *
 *   0041AF4E  8B 4D 08 8B 55 0C       the point and the slot
 *   0041AF54  D9 05 <focal>           fld the projection scale
 *   0041AF5A  D8 71 04                fdiv by the depth
 *   0041AF5D  D9 01 D8 C9             the point's x, multiplied by it
 *   0041AF61  D8 05 <centre x>        fadd the centre of the picture
 *   0041AF67  D9 5A 10                store the screen x
 *   0041AF6A  D8 49 08 D9 E0          the point's z, multiplied and negated
 *   0041AF6F  D8 05 <centre y>        fadd the centre of the picture
 */
static const uint8_t SIG_PROJECTION[] = {
    0x8B, 0x4D, 0x08, 0x8B, 0x55, 0x0C,
    0xD9, 0x05, 0x00, 0x00, 0x00, 0x00,              /* fld the projection scale  */
    0xD8, 0x71, 0x04,
    0xD9, 0x01, 0xD8, 0xC9,
    0xD8, 0x05, 0x00, 0x00, 0x00, 0x00,              /* fadd the centre, x        */
    0xD9, 0x5A, 0x10,
    0xD8, 0x49, 0x08, 0xD9, 0xE0,
    0xD8, 0x05, 0x00, 0x00, 0x00, 0x00               /* fadd the centre, y        */
};
static const uint8_t MSK_PROJECTION[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00
};
_Static_assert(sizeof SIG_PROJECTION == sizeof MSK_PROJECTION,
               "the projection pattern and its mask are different lengths");
#define OFFSET_FOCAL    8u
#define OFFSET_CENTRE_X 21u
#define OFFSET_CENTRE_Y 35u

static struct {
    const volatile uint32_t *camera;     /* the cell, read every frame: the camera moves */
    const volatile float    *focal_px;
    const volatile float    *centre_x;
    const volatile float    *centre_y;
    bool                     resolved;
} cam;

/* An absolute operand read out of a matched site, refused when it does not name a cell inside
 * the engine's own image. */
static bool cell_at(uintptr_t site, uint32_t offset, uintptr_t *out)
{
    uint32_t address = 0;

    if (!memory_read_u32(site + offset, &address) ||
        !memory_is_inside_image(address, sizeof(uint32_t))) {
        return false;
    }
    *out = (uintptr_t)address;
    return true;
}

bool sky_camera_resolve(void)
{
    uintptr_t site;
    uintptr_t camera_cell = 0;
    uintptr_t focal = 0;
    uintptr_t centre_x = 0;
    uintptr_t centre_y = 0;

    if (cam.resolved) {
        return true;
    }
    site = signature_find_unique(SIG_CAMERA_CELL, MSK_CAMERA_CELL, sizeof SIG_CAMERA_CELL);
    if (site == 0 || !cell_at(site, OFFSET_CAMERA_CELL, &camera_cell)) {
        log_warning("the current camera did not resolve, the sky cannot be turned with "
                    "the view");
        return false;
    }
    site = signature_find_unique(SIG_PROJECTION, MSK_PROJECTION, sizeof SIG_PROJECTION);
    if (site == 0 || !cell_at(site, OFFSET_FOCAL, &focal) ||
        !cell_at(site, OFFSET_CENTRE_X, &centre_x) || !cell_at(site, OFFSET_CENTRE_Y, &centre_y)) {
        log_warning("the world's own projection did not resolve, the sky cannot be put "
                    "on the screen the way the level is");
        return false;
    }
    cam.camera   = (const volatile uint32_t *)camera_cell;
    cam.focal_px = (const volatile float *)focal;
    cam.centre_x = (const volatile float *)centre_x;
    cam.centre_y = (const volatile float *)centre_y;
    cam.resolved = true;
    log_info("the camera is read from %08X and the projection from %08X, %08X and %08X, "
             "all three the world's own", (unsigned)camera_cell, (unsigned)focal,
             (unsigned)centre_x, (unsigned)centre_y);
    return true;
}

bool sky_camera_frame(sky_view_t *out)
{
    uintptr_t camera;
    float     matrix[12];
    int       i;

    if (!cam.resolved || out == NULL) {
        return false;
    }
    camera = (uintptr_t)*cam.camera;
    if (camera == 0 || !memory_try_read(camera + CAMERA_VIEW_MATRIX, matrix, sizeof matrix)) {
        return false;
    }
    /* The engine's transform reads the three axis vectors as columns, so the rotation's first row
     * is the x of each of them. */
    for (i = 0; i < 3; ++i) {
        out->rotation[i]     = matrix[i * 3 + 0];
        out->rotation[3 + i] = matrix[i * 3 + 1];
        out->rotation[6 + i] = matrix[i * 3 + 2];
    }
    out->focal_px = *cam.focal_px;
    out->centre_x = *cam.centre_x;
    out->centre_y = *cam.centre_y;
    return out->focal_px > 0.0f && out->centre_x > 0.0f && out->centre_y > 0.0f;
}

void sky_camera_rotate(const sky_view_t *view, const float *world, float *camera)
{
    camera[0] = view->rotation[0] * world[0] + view->rotation[1] * world[1] +
                view->rotation[2] * world[2];
    camera[1] = view->rotation[3] * world[0] + view->rotation[4] * world[1] +
                view->rotation[5] * world[2];
    camera[2] = view->rotation[6] * world[0] + view->rotation[7] * world[1] +
                view->rotation[8] * world[2];
}

void sky_camera_project(const sky_view_t *view, const float *camera, float *out_x, float *out_y,
                        float *out_rhw)
{
    float scale = view->focal_px / camera[1];

    *out_x = camera[0] * scale + view->centre_x;
    *out_y = -(camera[2] * scale) + view->centre_y;
    *out_rhw = 1.0f / camera[1];
}
