/* b3d_trailer.c: see b3d_trailer.h. */
#include "b3d_trailer.h"

#include "common/logging.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* A file longer than this is not a level, and reading the end of one is reading something else. */
#define B3D_FILE_BYTES_MAX (512u * 1024u * 1024u)

static uint32_t little_u32(const uint8_t *at)
{
    return (uint32_t)at[0] | ((uint32_t)at[1] << 8) | ((uint32_t)at[2] << 16) |
           ((uint32_t)at[3] << 24);
}

static bool tag_is(const uint8_t *record, const char *tag)
{
    uint32_t i;

    for (i = 0; i < B3D_TRAILER_TAG_CHARS; ++i) {
        if (tag[i] == '\0' || record[i] != (uint8_t)tag[i]) {
            return false;
        }
    }
    return tag[B3D_TRAILER_TAG_CHARS] == '\0';
}

void b3d_trailer_free(b3d_trailer_t *trailer)
{
    if (trailer != NULL) {
        free(trailer->bytes);
        trailer->bytes = NULL;
        trailer->size = 0;
    }
}

bool b3d_trailer_read(const char *path, b3d_trailer_t *out)
{
    uint8_t footer[B3D_TRAILER_FOOTER_BYTES];
    FILE   *file;
    long    length;
    uint32_t size;

    if (path == NULL || out == NULL) {
        return false;
    }
    memset(out, 0, sizeof *out);
    file = fopen(path, "rb");
    if (file == NULL) {
        return false;      /* the engine can open levels this reader cannot always reach */
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return false;
    }
    length = ftell(file);
    if (length <= (long)B3D_TRAILER_FOOTER_BYTES || (unsigned long)length > B3D_FILE_BYTES_MAX ||
        fseek(file, length - (long)B3D_TRAILER_FOOTER_BYTES, SEEK_SET) != 0 ||
        fread(footer, 1u, sizeof footer, file) != sizeof footer) {
        fclose(file);
        return false;
    }
    if (!tag_is(footer + 4, B3D_TRAILER_MAGIC)) {
        fclose(file);
        return false;      /* an ordinary level, with nothing of ours on the end of it */
    }

    size = little_u32(footer);
    if (size == 0u || size > B3D_TRAILER_BYTES_MAX ||
        (long)size > length - (long)B3D_TRAILER_FOOTER_BYTES) {
        log_warning("a level's trailer claims %u bytes, which does not fit in the file; it is "
                    "left alone", (unsigned)size);
        fclose(file);
        return false;
    }
    out->bytes = (uint8_t *)malloc(size);
    if (out->bytes == NULL) {
        fclose(file);
        return false;
    }
    if (fseek(file, length - (long)B3D_TRAILER_FOOTER_BYTES - (long)size, SEEK_SET) != 0 ||
        fread(out->bytes, 1u, size, file) != size) {
        log_warning("a level's trailer could not be read back whole; it is left alone");
        b3d_trailer_free(out);
        fclose(file);
        return false;
    }
    out->size = size;
    fclose(file);
    return true;
}

bool b3d_trailer_block(const b3d_trailer_t *trailer, const char *tag, const uint8_t **out_bytes,
                       uint32_t *out_size)
{
    uint32_t at = 0;

    if (trailer == NULL || trailer->bytes == NULL || tag == NULL || out_bytes == NULL ||
        out_size == NULL) {
        return false;
    }
    *out_bytes = NULL;
    *out_size = 0;
    while (at + B3D_TRAILER_BLOCK_HEADER_BYTES <= trailer->size) {
        const uint8_t *record = trailer->bytes + at;
        uint32_t       size = little_u32(record + B3D_TRAILER_TAG_CHARS);
        uint32_t       body = at + B3D_TRAILER_BLOCK_HEADER_BYTES;

        if (size > trailer->size - body) {
            return false;      /* a block longer than what is left: the payload is cut short */
        }
        if (tag_is(record, tag)) {
            *out_bytes = trailer->bytes + body;
            *out_size = size;
            return true;
        }
        at = body + size;      /* a block this build does not know is stepped over */
    }
    return false;
}
