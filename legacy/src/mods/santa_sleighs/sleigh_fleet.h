/* sleigh_fleet.h: which vehicle gets which sleigh, and the parts of it the sleigh stands in for,
 * with no engine in it.
 *
 * Every number is in the vehicle's own space, with the parts where its one animation puts them. */
#ifndef SANTA_SLEIGHS_SLEIGH_FLEET_H
#define SANTA_SLEIGHS_SLEIGH_FLEET_H

#include "sleigh_shape.h"

#include <stddef.h>
#include <stdint.h>

typedef enum sleigh_kind {
    SLEIGH_STAP,
    SLEIGH_TANK,
    SLEIGH_TANK_LOW,
    SLEIGH_TAXI,
    SLEIGH_MTT,
    SLEIGH_MTT_LOW,
    SLEIGH_OWN,                /* the player's */
    SLEIGH_KINDS
} sleigh_kind_t;

typedef enum sleigh_part {
    SLEIGH_NOT_OURS,
    SLEIGH_KEPT,               /* drawn as the game draws it */
    SLEIGH_HIDDEN,             /* left out, the sleigh stands there */
    SLEIGH_BODY                /* left out, and the sleigh is drawn with its matrix */
} sleigh_part_t;

const sleigh_cut_t *sleigh_fleet_cut(sleigh_kind_t kind);

/* What becomes of the mesh `mesh` of the model `model`, both names in records of that many
 * characters, and the sleigh of that model in `kind`. */
sleigh_part_t sleigh_fleet_find(const char *model, size_t model_size, const char *mesh,
                                size_t mesh_size, sleigh_kind_t *kind);

/* Whether a mesh can be one of the parts left out, by the first letters of its name. */
bool sleigh_fleet_may_be(const char *mesh);

/* From the body mesh's own space to the one the cut is in, `low` and `high` the corners of what the
 * mesh fills. False when the body has another size than the game's, so that the sleigh would not
 * fit it. */
bool sleigh_fleet_shift(sleigh_kind_t kind, const float low[3], const float high[3],
                        float shift[3]);

#endif /* SANTA_SLEIGHS_SLEIGH_FLEET_H */
