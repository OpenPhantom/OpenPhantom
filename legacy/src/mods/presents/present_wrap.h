/* present_wrap.h: which pickups are wrapped and in what colours, with no engine in it. */
#ifndef PRESENTS_PRESENT_WRAP_H
#define PRESENTS_PRESENT_WRAP_H

#include <stddef.h>

/* The paints of a present. */
#define PRESENT_PAPER  0u
#define PRESENT_RIBBON 1u
#define PRESENT_PAINTS 2u

typedef enum present_part {
    PRESENT_NONE,            /* not one of ours: the engine draws it */
    PRESENT_WRAPPED,         /* the mesh the box goes round */
    PRESENT_HIDDEN           /* a second mesh of the same thing, inside the box */
} present_part_t;

/* What becomes of the mesh called `mesh` on the model called `model`, each at most `size`
 * characters. `paint` gets the two colours, 0 to 255 a channel, for a wrapped one. */
present_part_t present_wrap_find(const char *model, size_t model_size, const char *mesh,
                                 size_t mesh_size, const float (**paint)[3]);

#endif /* PRESENTS_PRESENT_WRAP_H */
