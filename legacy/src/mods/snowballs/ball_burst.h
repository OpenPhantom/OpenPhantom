/* ball_burst.h: the cloud of snow a snowball bursts into, with no engine in it.
 *
 * Two things at once: soft round puffs of powder that swell and fade, and small lumps thrown out
 * that fall. Where every piece is follows from the burst's age and its seed alone, so a burst is
 * a handful of numbers and stands still when its age does.
 */
#ifndef SNOWBALLS_BALL_BURST_H
#define SNOWBALLS_BALL_BURST_H

#include "common/world_draw.h"
#include "common/world_project.h"

#include <stdbool.h>
#include <stdint.h>

/* Bursts in the air at once. One more takes the place of the oldest. */
#define BALL_BURST_MOST     8u

#define BALL_PUFFS          10u
#define BALL_PUFF_SEGMENTS  12u
#define BALL_LUMPS          48u
#define BALL_BURST_VERTICES (BALL_PUFFS * BALL_PUFF_SEGMENTS * 3u + BALL_LUMPS * 6u)

/* How long a burst is seen, in seconds. */
#define BALL_BURST_SECONDS  1.4f

typedef struct ball_burst {
    bool     live;
    float    origin[3];
    float    age;
    float    size;       /* multiplies how far everything goes and how big the puffs are */
    uint32_t rgb;        /* 0x00RRGGBB, the snow in the light it burst in */
    uint32_t seed;
} ball_burst_t;

typedef struct ball_bursts {
    ball_burst_t burst[BALL_BURST_MOST];
    uint32_t     started;                /* counts up, the next burst's seed */
} ball_bursts_t;

/* Starts a burst at `origin`. `light` is 0 to 1 a channel; it is held to at least a third, so
 * a burst in a dark room can still be seen. An origin that is not finite starts nothing. */
void ball_burst_start(ball_bursts_t *bursts, const float origin[3], const float light[3],
                      float size);

/* Every burst `seconds` older, and those past their time gone. */
void ball_burst_step(ball_bursts_t *bursts, float seconds);

/* Whether any burst is live. */
bool ball_burst_any(const ball_bursts_t *bursts);

/* Builds one burst as a triangle list for this view, alpha in the diffuse word and the world's
 * fog in the specular one. `out` holds BALL_BURST_VERTICES. Answers how many it wrote; a piece
 * behind the eye, against it or past the end of the fog is left out. */
uint32_t ball_burst_build(const ball_burst_t *burst, const world_view_t *view,
                          world_tl_vertex_t *out);

#endif /* SNOWBALLS_BALL_BURST_H */
