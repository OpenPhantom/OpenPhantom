/* ball_models.h: which models show a grenade, and where on them it is.
 *
 * Two answers. The grenade's own model, worn by one in flight and by one lying in a level to be
 * picked up; and the model of a hero, which carries every weapon as a node of its own and shows the
 * one in the hand. A model is looked through once, when it is first drawn, and the answer is kept
 * by its address; what it held is compared on every draw, so another level's model at the same
 * address is looked through again.
 */
#ifndef SNOWBALLS_BALL_MODELS_H
#define SNOWBALLS_BALL_MODELS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BALL_SPOTS_MOST   3u
#define BALL_CHAIN_MOST  16u

/* One grenade on a model. */
typedef struct ball_spot {
    uint32_t node_num;                 /* the node's matrix slot */
    uint32_t mesh;                     /* its mesh in the first geoset */
    uint32_t colour_slot;
    uint32_t vertex_count;
    uint32_t chain[BALL_CHAIN_MOST];   /* the hidden slots from the node up to the root */
    uint32_t chain_count;
    float    middle[3];                /* of the mesh, in the node's frame */
    float    radius;                   /* the furthest of its vertices from there */
} ball_spot_t;

typedef struct ball_model {
    uint32_t    model;                 /* the record's address, 0 for an empty place */
    char        name[0x24];
    uint32_t    nodes;
    uint32_t    node_count;
    uint32_t    spot_count;            /* 0 for a model with no grenade on it */
    ball_spot_t spot[BALL_SPOTS_MOST];
} ball_model_t;

/* Whether a 3DO name, of at most `size` characters, is one of the three grenades'. */
bool ball_models_is_grenade(const char *name, size_t size);

/* Whether a node of that name holds a grenade in a hero's hand. Only the heroes' models have
 * nodes of these names. */
bool ball_models_is_held(const char *name, size_t size);

/* The answer for the model record at `model`, or NULL when it could not be read. The pointer is
 * good until the next call. */
const ball_model_t *ball_models_find(uint32_t model);

#endif /* SNOWBALLS_BALL_MODELS_H */
