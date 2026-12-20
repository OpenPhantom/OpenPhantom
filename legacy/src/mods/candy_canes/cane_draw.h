/* cane_draw.h: the cane drawn in place of a blade.
 *
 * rdMesh_draw is detoured. A blade is a mesh of four corners whose name starts with "sabreblad", on
 * every rig that has a lightsaber, so no list of characters is kept. When one comes by, the cane
 * goes to the device in its place, in the matrix and between the corners the engine was about to
 * draw it with. That is also how it grows out of the hilt and back, and how a far player's blade,
 * whose corners are swapped in for the length of the call, gets a cane of its own length.
 */
#ifndef CANDY_CANES_CANE_DRAW_H
#define CANDY_CANES_CANE_DRAW_H

#include "cane_shape.h"

#include <stdbool.h>

typedef struct cane_look {
    cane_style_t style;
    bool         own_colours;     /* the stripes in the blade's colour, not in red */
} cane_look_t;

/* Places the detour on rdMesh_draw. False when it could not be placed; nothing then stands. */
bool cane_draw_install(void);

void cane_draw_set_look(const cane_look_t *look);

/* The next cane drawn says so in the log, once. */
void cane_draw_reset_report(void);

#endif /* CANDY_CANES_CANE_DRAW_H */
