/* cane_colour.h: the colours of a candy cane and of the light round it, with no engine in it. */
#ifndef CANDY_CANES_CANE_COLOUR_H
#define CANDY_CANES_CANE_COLOUR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The glow round a blade as the engine colours it, by the name of the actor that holds it
 * (halo_attachToThing, 0x0043993E): blue for Obi-Wan, green for Qui-Gon, red for Maul. */
#define CANE_GLOW_BLUE  0x000000FFu
#define CANE_GLOW_GREEN 0x0000FF00u
#define CANE_GLOW_RED   0x00FF0000u

/* What stands between two stripes, 0 to 255 a channel. */
extern const float CANE_WHITE[3];

/* The light a red cane throws on the floor round it, 0 to 255 a channel. */
extern const float CANE_FLOOR_LIGHT[3];

/* The stripe's colour, 0 to 255 a channel. Red, unless `own` asks for the colour of the blade, read
 * from the name of the model that holds it, at most `size` characters. */
const float *cane_colour_stripe(const char *model, size_t size, bool own);

/* The glow for a cane where the engine has `glow`: a red one when the stripes are red, the engine's
 * own when they are the blade's. A glow that is none of a lightsaber's three is handed back. */
uint32_t cane_colour_glow(uint32_t glow, bool own);

#endif /* CANDY_CANES_CANE_COLOUR_H */
