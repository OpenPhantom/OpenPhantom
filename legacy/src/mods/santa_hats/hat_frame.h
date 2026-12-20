/* hat_frame.h: the hat's two colours. The rest of a hat's frame arithmetic is
 * common/model_frame.h's. */
#ifndef SANTA_HATS_HAT_FRAME_H
#define SANTA_HATS_HAT_FRAME_H

#include "common/model_frame.h"

#include <stdbool.h>
#include <stdint.h>

/* The colour of one hat vertex: model_shade over the red of the tube, or over the white of the
 * brim and the bobble. */
uint32_t hat_shade(bool white, const float light[3], float facing, float tone);

#endif /* SANTA_HATS_HAT_FRAME_H */
