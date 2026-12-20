/* model_frame.h: the arithmetic of drawing a small mesh on a model, with no engine in it.
 *
 * A DLL builds its mesh once and this carries it to the screen each frame: the matrix products,
 * the light on the model, the colour of each vertex and the triangles too near the eye to draw.
 * Matrices are the engine's mat34, three basis rows and then the translation (mat34_transform at
 * 0x0047E34D).
 */
#ifndef COMMON_MODEL_FRAME_H
#define COMMON_MODEL_FRAME_H

#include <stdbool.h>
#include <stdint.h>

/* `v` made unit length. False, and `v` untouched, when it is not a direction. */
bool model_unit(float v[3]);

/* out = a after b, the composition bapmap_matMul3 (0x0047DAD6) forms: out(p) = a(b(p)). `out`
 * may not be either input. */
void model_compose(const float a[12], const float b[12], float out[12]);

/* A point through a matrix, as mat34_transform does. */
void model_transform(const float m[12], const float point[3], float out[3]);

/* A direction through the rotation part of a matrix, made unit length again; the matrix may
 * carry a scale. False when the result is not a direction. */
bool model_turn(const float m[12], const float direction[3], float out[3]);

/* The average light on a mesh, 0 to 1 a channel, from the lit vertex colours the engine wrote
 * for it (0xFFRRGGBB, baplight_packColour at 0x004074D4). Words without the 0xFF alpha were never
 * written by the lighting and are left out. False when no word counts. */
bool model_light(const uint32_t *colours, uint32_t count, float light[3]);

/* The colour of one vertex, 0x00RRGGBB: `base` (0 to 255 a channel) times the light, times a term
 * that darkens a surface turned away from the eye, times the vertex's own `tone`. `facing` is the
 * cosine between the surface and the direction to the eye; a surface turned fully away keeps 60%
 * of its colour. A tone that is not a positive number counts as 1. */
uint32_t model_shade(const float base[3], const float light[3], float facing, float tone);

/* Copies the triangles of `index` (`count` indices) whose three vertices all lie at `nearest` or
 * further from the eye, by `depth` per vertex, into `out`, and answers how many indices it wrote.
 * A triangle with a vertex index of `vertex_count` or more, or a depth that is not a number, is
 * dropped; a trailing part triangle is ignored. */
uint32_t model_keep(const uint16_t *index, uint32_t count, const float *depth,
                  uint32_t vertex_count, float nearest, uint16_t *out);

#endif /* COMMON_MODEL_FRAME_H */
