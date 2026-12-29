/* solid_railing.h: the railing of the first level's hangar holds the droid behind it. */
#ifndef GROUND_CLIP_FIX_SOLID_RAILING_H
#define GROUND_CLIP_FIX_SOLID_RAILING_H

#include <stdbool.h>

/* Reads its own key, [ground_clip_fix] SolidRailing. False, said in the log, when it is off or the
 * wall probe did not resolve; the rest of this module stands without it. */
bool solid_railing_install(void);

#endif /* GROUND_CLIP_FIX_SOLID_RAILING_H */
