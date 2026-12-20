/* sleigh_draw.h: one sleigh into the picture, and the light on a model. */
#ifndef SANTA_SLEIGHS_SLEIGH_DRAW_H
#define SANTA_SLEIGHS_SLEIGH_DRAW_H

#include "sleigh_fleet.h"

#include "common/model_records.h"

#include <stdbool.h>

/* Whether sleighs can be drawn: true until the device refuses one. */
bool sleigh_draw_works(void);

/* Draws the sleigh of `kind` through `matrix`, from the space of its cut to the world. */
void sleigh_draw(sleigh_kind_t kind, const float matrix[12], const float light[3]);

/* The average light on the first part of the model that the engine lights itself, 0 to 1 a channel.
 * A part the sleigh stands in for is passed over, since nothing lights it any more. With no such
 * part it is the light of a day outdoors. */
void sleigh_light(const rd_thing_t *thing, const rd_model_t *model, float light[3]);

#endif /* SANTA_SLEIGHS_SLEIGH_DRAW_H */
