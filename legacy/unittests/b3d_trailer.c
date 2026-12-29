/* b3d_trailer.c: reading what the editor appended to a level, checked against files this test
 * writes.
 *
 * The reader runs on whatever file the engine opened, which includes every level of the game as
 * it shipped. So the two things worth proving are that an ordinary file is refused quietly, and
 * that a footer claiming more than the file holds is refused: a size read out of a file is an
 * allocation somebody else chose.
 */
#include "unittest.h"

#include "b3d_trailer.h"

#include <stdio.h>
#include <string.h>

static void put_u32(unsigned char *at, unsigned value)
{
    at[0] = (unsigned char)(value & 0xFFu);
    at[1] = (unsigned char)((value >> 8) & 0xFFu);
    at[2] = (unsigned char)((value >> 16) & 0xFFu);
    at[3] = (unsigned char)((value >> 24) & 0xFFu);
}

/* A file of `body` filler bytes, then `payload`, then a footer naming `claimed` bytes. */
static int write_file(const char *path, unsigned body, const char *payload, unsigned payload_size,
                      unsigned claimed, const char *magic)
{
    unsigned char footer[B3D_TRAILER_FOOTER_BYTES];
    FILE *file = fopen(path, "wb");
    unsigned i;

    if (file == NULL) {
        return 0;
    }
    for (i = 0; i < body; ++i) {
        fputc('.', file);
    }
    if (payload_size != 0u) {
        fwrite(payload, 1, payload_size, file);
    }
    put_u32(footer, claimed);
    memcpy(footer + 4, magic, 8);
    fwrite(footer, 1, sizeof footer, file);
    fclose(file);
    return 1;
}

/* One block: an eight character tag, a size, then its bytes. */
static unsigned put_block(unsigned char *at, const char *tag, const char *body, unsigned size)
{
    memcpy(at, tag, 8);
    put_u32(at + 8, size);
    memcpy(at + 12, body, size);
    return 12u + size;
}

int main(void)
{
    b3d_trailer_t  trailer;
    unsigned char  payload[64];
    unsigned       used;
    const uint8_t *block = NULL;
    uint32_t       size = 0;

    ut_section("a file with nothing of ours on the end");
    ut_check(!b3d_trailer_read("b3d_trailer_absent.b3d", &trailer),
             "a file that is not there is refused quietly");
    ut_check(write_file("b3d_trailer_plain.b3d", 300u, NULL, 0u, 7u, "NOTOURS!") != 0,
             "the test wrote a file whose last bytes are somebody else's");
    ut_check(!b3d_trailer_read("b3d_trailer_plain.b3d", &trailer),
             "and it is refused, since the magic is not ours");

    ut_section("a footer that does not fit the file");
    ut_check(write_file("b3d_trailer_big.b3d", 32u, NULL, 0u, 4096u, B3D_TRAILER_MAGIC) != 0,
             "the test wrote a footer claiming more than the file holds");
    ut_check(!b3d_trailer_read("b3d_trailer_big.b3d", &trailer),
             "and the claim is refused before anything is allocated");
    ut_check(write_file("b3d_trailer_zero.b3d", 32u, NULL, 0u, 0u, B3D_TRAILER_MAGIC) != 0,
             "the test wrote a footer claiming nothing at all");
    ut_check(!b3d_trailer_read("b3d_trailer_zero.b3d", &trailer), "and that is refused too");

    ut_section("a trailer the editor wrote");
    used = put_block(payload, "OPX_ONE ", "first", 5u);
    used += put_block(payload + used, "OPX_TWO ", "second", 6u);
    ut_check(write_file("b3d_trailer_good.b3d", 128u, (const char *)payload, used, used,
                        B3D_TRAILER_MAGIC) != 0, "the test wrote a trailer of two blocks");
    ut_check(b3d_trailer_read("b3d_trailer_good.b3d", &trailer), "and it is read");
    ut_check(trailer.size == used, "with the payload it claimed");

    ut_section("finding a block inside it");
    ut_check(b3d_trailer_block(&trailer, "OPX_ONE ", &block, &size) && size == 5u &&
             memcmp(block, "first", 5) == 0, "the first block comes back whole");
    ut_check(b3d_trailer_block(&trailer, "OPX_TWO ", &block, &size) && size == 6u &&
             memcmp(block, "second", 6) == 0,
             "and so does the second, so a block this build does not know is stepped over");
    ut_check(!b3d_trailer_block(&trailer, "OPX_NONE", &block, &size),
             "a tag the trailer does not carry is refused");
    ut_check(block == NULL && size == 0u, "and answers nothing, not the last block it found");
    b3d_trailer_free(&trailer);
    ut_check(trailer.bytes == NULL && trailer.size == 0u, "freeing leaves nothing behind");

    ut_section("a payload cut short inside a block");
    used = put_block(payload, "OPX_ONE ", "first", 5u);
    put_u32(payload + 8, 900u);      /* a block longer than the payload that holds it */
    ut_check(write_file("b3d_trailer_short.b3d", 64u, (const char *)payload, used, used,
                        B3D_TRAILER_MAGIC) != 0, "the test wrote one");
    ut_check(b3d_trailer_read("b3d_trailer_short.b3d", &trailer), "the trailer itself still reads");
    ut_check(!b3d_trailer_block(&trailer, "OPX_ONE ", &block, &size),
             "but the block is refused, with no read past the end of the payload");
    b3d_trailer_free(&trailer);

    return ut_summary("b3d trailer");
}
