/* bolt_colour.h: which models are bolts and the colour each has, with no engine in it. */
#ifndef HOLIDAY_BOLTS_BOLT_COLOUR_H
#define HOLIDAY_BOLTS_BOLT_COLOUR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BOLT_RED     0u
#define BOLT_GREEN   1u
#define BOLT_COLOURS 2u

/* 0 to 255 a channel. */
extern const float BOLT_PAINT[BOLT_COLOURS][3];

/* As many bolts as are told apart at a time. Past that the one not drawn for longest gives up its
 * place. */
#define BOLTS_MOST 64u

/* A bolt that was not drawn for this long is over, and its place in memory may be the next
 * one's. */
#define BOLT_GONE_MS 100u

typedef struct bolt_colours {
    struct {
        uint32_t key;
        uint32_t seen;
        uint32_t colour;
    } bolt[BOLTS_MOST];
    uint32_t next;               /* the colour of the next new one */
} bolt_colours_t;

/* Whether the model of this name, in a record of `size` characters, is a blaster's bolt. */
bool bolt_model(const char *name, size_t size);

/* The colour of the bolt `key` at `now`, in milliseconds: the one it had, or for a new bolt the
 * other one than the bolt before it. A `key` of 0 is always red. */
uint32_t bolt_colour_of(bolt_colours_t *colours, uint32_t key, uint32_t now);

/* Two streaks fly side by side in some bolts; the second, told by its mesh's name, has the other
 * colour. */
bool bolt_second_mesh(const char *name, size_t size);

#endif /* HOLIDAY_BOLTS_BOLT_COLOUR_H */
