/* sky_data.c: the sky block a level carries, checked without a level.
 *
 * Every byte here came off a stranger's disk, so the sizes in it are somebody else's numbers. A
 * face size that does not fit the block it sits in would be an allocation and a read past the end
 * of it, so the boundaries are what this covers: a block cut short, a face larger than the reader
 * takes, a version it does not know, and a sky nobody actually painted.
 */
#include "unittest.h"

#include "sky_data.h"

#include <stdlib.h>
#include <string.h>

static unsigned char block[4096];

static void put_u16(unsigned char *at, unsigned value)
{
    at[0] = (unsigned char)(value & 0xFFu);
    at[1] = (unsigned char)((value >> 8) & 0xFFu);
}

/* A block header, then `faces` face records. Each face is `side` square unless `side` is 0, which
 * writes a face the author did not paint. Answers how many bytes were written. */
static unsigned build(unsigned version, unsigned faces, unsigned side)
{
    unsigned at = 4u;
    unsigned i;

    memset(block, 0, sizeof block);
    put_u16(block, version);
    put_u16(block + 2, faces);
    for (i = 0; i < faces; ++i) {
        put_u16(block + at, side);
        put_u16(block + at + 2, side);
        block[at + 4] = (unsigned char)SKY_DATA_FORMAT_BGR24;
        at += 8u;
        if (side != 0u) {
            unsigned pixels = side * side;
            unsigned p;

            for (p = 0; p < pixels; ++p) {
                block[at + p * 3u + 0] = 0x10;    /* blue  */
                block[at + p * 3u + 1] = 0x20;    /* green */
                block[at + p * 3u + 2] = 0x30;    /* red   */
            }
            at += pixels * 3u;
        }
    }
    return at;
}

int main(void)
{
    sky_data_t data;
    unsigned   size;

    ut_section("a sky the editor wrote");
    size = build(SKY_DATA_VERSION, 6u, 2u);
    ut_check(sky_data_read(block, size, &data), "six painted faces are read");
    ut_check(data.face[SKY_FACE_NORTH].width == 2u && data.face[SKY_FACE_NORTH].height == 2u,
             "each at the size it was written");
    ut_check((data.face[SKY_FACE_NORTH].pixels[0] & 0x00FFFFFFu) == 0x00302010u,
             "with blue, green and red read in the order the block stores them");
    ut_check((data.face[SKY_FACE_NORTH].pixels[0] >> 24) == 0xFFu, "and an opaque alpha");
    ut_check(data.face[SKY_FACE_DOWN].pixels != NULL, "the last face is there as well");
    sky_data_free(&data);
    ut_check(data.face[SKY_FACE_NORTH].pixels == NULL, "freeing leaves nothing behind");

    ut_section("faces the author did not paint");
    size = build(SKY_DATA_VERSION, 6u, 0u);
    ut_check(!sky_data_read(block, size, &data),
             "a sky with no face painted at all is refused, since it would draw nothing");
    size = build(SKY_DATA_VERSION, 2u, 2u);
    ut_check(sky_data_read(block, size, &data), "a sky with two faces is read");
    ut_check(data.face[SKY_FACE_NORTH].pixels != NULL && data.face[SKY_FACE_UP].pixels == NULL,
             "and the faces it does not carry are left empty, with nothing invented for them");
    sky_data_free(&data);

    ut_section("what a stranger's file can say");
    size = build(SKY_DATA_VERSION, 6u, 2u);
    ut_check(!sky_data_read(block, 3u, &data), "a block shorter than its own header is refused");
    ut_check(!sky_data_read(block, size - 4u, &data),
             "a block cut short inside a face is refused, with no read past its end");
    ut_check(!sky_data_read(NULL, size, &data), "no block at all is refused");

    size = build(SKY_DATA_VERSION + 1u, 6u, 2u);
    ut_check(!sky_data_read(block, size, &data),
             "a version this build does not know is refused whole, not guessed at");

    size = build(SKY_DATA_VERSION, 1u, 2u);
    put_u16(block + 4, 9000u);
    put_u16(block + 6, 9000u);
    ut_check(!sky_data_read(block, size, &data),
             "a face larger than this reads is refused before anything is allocated");

    size = build(SKY_DATA_VERSION, 1u, 2u);
    block[8] = 0x7F;                  /* a format byte from a later version */
    ut_check(!sky_data_read(block, size, &data),
             "a face format this build cannot unpack is refused");

    return ut_summary("sky data");
}
