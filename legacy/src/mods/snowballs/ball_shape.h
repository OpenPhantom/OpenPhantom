/* ball_shape.h: the snowball's mesh, with no engine in it.
 *
 * A round ball with a hand packed surface: every vertex stands out of the sphere by a fixed,
 * uneven amount and carries an uneven tone. Built once for a radius of 1 and scaled to whatever
 * it has to cover.
 */
#ifndef SNOWBALLS_BALL_SHAPE_H
#define SNOWBALLS_BALL_SHAPE_H

#include <stdbool.h>
#include <stdint.h>

#define BALL_SEGMENTS  12u
#define BALL_RINGS     7u      /* between the two poles */
#define BALL_VERTICES  (BALL_SEGMENTS * BALL_RINGS + 2u)
#define BALL_TRIANGLES (BALL_SEGMENTS * BALL_RINGS * 2u)
#define BALL_INDICES   (BALL_TRIANGLES * 3u)

typedef struct ball_mesh {
    float    position[BALL_VERTICES][3];   /* 1.12 to 1.20 from the middle */
    float    normal[BALL_VERTICES][3];
    float    tone[BALL_VERTICES];          /* 0.88 to 1 */
    uint16_t index[BALL_INDICES];
} ball_mesh_t;

/* Fills `mesh`. No face comes nearer to the middle than 1, so the ball drawn at a scale of r
 * hides anything that fits in a sphere of radius r about its middle. */
void ball_shape_build(ball_mesh_t *mesh);

/* The middle of the box around `count` points and the furthest any of them stands from it. False
 * for no points, one that is not a finite number, or points that are all in one place. */
bool ball_shape_measure(const float (*points)[3], uint32_t count, float middle[3],
                        float *radius);

#endif /* SNOWBALLS_BALL_SHAPE_H */
