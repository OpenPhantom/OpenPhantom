/* b3d_trailer.h: reading what the editor appended to the end of a level file.
 *
 * Why a trailer and not a chunk. A B3D is a run of records, each an eight character tag and a
 * four byte size, and the obvious place for the editor's own data is one more record. Two
 * measurements rule it out.
 *
 * The engine's walk stops on an unknown tag. It looks a tag up in its table of twenty three and
 * an unknown one resolves to the index one past the last, which fails the walk's own bound. The
 * block is stepped over once and the walk ends, so every record after it would never load. Only
 * a block placed after B3D_END1, where the walk has already stopped, is safe.
 *
 * And a level's records are compressed. The file opens with one plain record, B3D FILE, whose
 * body is the 2200 byte header; the header carries a packed flag, and every level the game ships
 * has it set, so everything after that header is a compressed stream the engine reads through its
 * own decompressor. A reader that walks records from the front would have to decompress the whole
 * level to reach the end of it. (Measured over the eleven levels in the shipped data.)
 *
 * A trailer answers both. It sits after everything the engine reads, so the engine never reaches
 * it, and it is found from the end of the file rather than by walking to it, so the compression
 * in front of it does not matter. A level carrying one loads in the unmodified game exactly as it
 * did before.
 *
 * The layout. The last twelve bytes of the file are the footer: a four byte payload size, then an
 * eight character magic. The payload sits immediately before them. Inside the payload is a run of
 * blocks, each an eight character tag and a four byte size, which is where this file's own walk
 * happens and where a tag it does not know is skipped properly rather than ending anything. That
 * is what lets the editor add a second kind of block later without an older build of this module
 * refusing the level.
 *
 * Internal to editor_b3d_compatibility.
 */
#ifndef EDITOR_B3D_COMPATIBILITY_B3D_TRAILER_H
#define EDITOR_B3D_COMPATIBILITY_B3D_TRAILER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define B3D_TRAILER_MAGIC       "OPX_EXT1"
#define B3D_TRAILER_TAG_CHARS   8u
#define B3D_TRAILER_FOOTER_BYTES 12u
#define B3D_TRAILER_BLOCK_HEADER_BYTES 12u

/* The largest payload this reads into memory. Six faces at 256 pixels square and three bytes a
 * pixel is a little over a megabyte; this leaves room for more without letting a damaged size
 * field ask for an arbitrary allocation. */
#define B3D_TRAILER_BYTES_MAX (16u * 1024u * 1024u)

typedef struct b3d_trailer {
    uint8_t *bytes;     /* the payload, freed with b3d_trailer_free */
    uint32_t size;
} b3d_trailer_t;

/* Reads the trailer of the level file at `path`. False when the file cannot be opened, has no
 * footer, or the footer does not describe a payload that fits inside the file; only a footer that
 * is present and wrong is logged, since a level without one is the ordinary case. */
bool b3d_trailer_read(const char *path, b3d_trailer_t *out);

void b3d_trailer_free(b3d_trailer_t *trailer);

/* Finds the block tagged `tag` inside a payload, writing where it starts and how long it is.
 * A tag this does not know is stepped over. False when the payload holds no such block or is cut
 * short inside one. `tag` is eight characters. */
bool b3d_trailer_block(const b3d_trailer_t *trailer, const char *tag, const uint8_t **out_bytes,
                       uint32_t *out_size);

#endif /* EDITOR_B3D_COMPATIBILITY_B3D_TRAILER_H */
