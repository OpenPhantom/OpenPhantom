/* sky_data.c: see sky_data.h. */
#include "sky_data.h"

#include "common/logging.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define HEADER_BYTES 4u
#define FACE_HEADER_BYTES 8u

/* A face larger than this is refused before anything is allocated. The engine's texture path clamps
 * a page to 256 on each axis and crops what is past it, so a face beyond this is already more
 * than the device will take. */
#define FACE_SIDE_MAX 4096u

static uint32_t little_u16(const uint8_t *at)
{
    return (uint32_t)at[0] | ((uint32_t)at[1] << 8);
}

void sky_data_free(sky_data_t *data)
{
    uint32_t i;

    if (data == NULL) {
        return;
    }
    for (i = 0; i < (uint32_t)SKY_FACE_COUNT; ++i) {
        free(data->face[i].pixels);
        data->face[i].pixels = NULL;
        data->face[i].width = 0;
        data->face[i].height = 0;
    }
}

/* One face, from its record to its pixels. `at` is moved past whatever was read. False when the
 * block ends inside the face. */
static bool read_face(const uint8_t *bytes, uint32_t size, uint32_t *at, sky_image_t *out)
{
    uint32_t width;
    uint32_t height;
    uint32_t format;
    uint32_t pixels;
    uint32_t i;

    if (*at + FACE_HEADER_BYTES > size) {
        return false;
    }
    width = little_u16(bytes + *at);
    height = little_u16(bytes + *at + 2u);
    format = bytes[*at + 4u];
    *at += FACE_HEADER_BYTES;

    if (width == 0u || height == 0u) {
        return true;      /* a face the author did not paint */
    }
    if (width > FACE_SIDE_MAX || height > FACE_SIDE_MAX) {
        log_warning("a sky face of %u by %u is past what this reads, and is left out",
                    (unsigned)width, (unsigned)height);
        return false;
    }
    pixels = width * height;
    if (format != SKY_DATA_FORMAT_BGR24 || pixels > (size - *at) / 3u) {
        return false;
    }
    out->pixels = (uint32_t *)malloc((size_t)pixels * sizeof(uint32_t));
    if (out->pixels == NULL) {
        return false;
    }
    for (i = 0; i < pixels; ++i) {
        const uint8_t *bgr = bytes + *at + i * 3u;

        out->pixels[i] = 0xFF000000u | ((uint32_t)bgr[2] << 16) | ((uint32_t)bgr[1] << 8) |
                         (uint32_t)bgr[0];
    }
    out->width = width;
    out->height = height;
    *at += pixels * 3u;
    return true;
}

bool sky_data_read(const uint8_t *bytes, uint32_t size, sky_data_t *out)
{
    uint32_t at = HEADER_BYTES;
    uint32_t version;
    uint32_t faces;
    uint32_t painted = 0;
    uint32_t i;

    if (bytes == NULL || out == NULL || size < HEADER_BYTES) {
        return false;
    }
    memset(out, 0, sizeof *out);
    version = little_u16(bytes);
    faces = little_u16(bytes + 2u);
    if (version != SKY_DATA_VERSION) {
        log_warning("a level carries a sky written to version %u, which this build does not read; "
                    "the level is drawn without one", (unsigned)version);
        return false;
    }
    if (faces > (uint32_t)SKY_FACE_COUNT) {
        faces = (uint32_t)SKY_FACE_COUNT;   /* a later version may add one; read what is known */
    }
    for (i = 0; i < faces; ++i) {
        if (!read_face(bytes, size, &at, &out->face[i])) {
            log_warning("a level's sky ends inside its %u face, and is left out", (unsigned)i);
            sky_data_free(out);
            return false;
        }
        if (out->face[i].pixels != NULL) {
            ++painted;
        }
    }
    if (painted == 0u) {
        sky_data_free(out);
        return false;
    }
    return true;
}
