/* hat_cache.h: one hat per model, measured once.
 *
 * The first time a model is drawn with the switch on, its node records are searched for the head,
 * the head mesh's vertices are measured and the hat is built (hat_shape.h). The answer, a hat or
 * no hat, is kept by the model record's address. Every later frame only checks that the record
 * still says what it said when the hat was built and that the head node is still named "head";
 * a model freed and another loaded at the same address is measured again.
 */
#ifndef SANTA_HATS_HAT_CACHE_H
#define SANTA_HATS_HAT_CACHE_H

#include "hat_mesh.h"

#include "common/model_records.h"

#include <stdbool.h>
#include <stdint.h>

/* The longest chain from the head up to the root this measures. The census's longest, head and
 * root counted, is 8 nodes. */
#define HAT_CHAIN_MOST 16u

typedef struct hat_model {
    uintptr_t      model;          /* the rdModel3 */
    rd_model_t header;         /* what the record held when this was measured */
    bool           wears;          /* a hat is drawn on this model */
    uintptr_t      head_node;      /* the head's node record */
    uint32_t       head_num;       /* its matrix and hidden slot */
    uint32_t       head_mesh;      /* its mesh, the slot in the hidden mesh list */
    uint32_t       colour_slot;    /* the head mesh's colour array in the thing */
    uint32_t       head_vertices;  /* and that array's length */
    uint32_t       chain_count;    /* nodes from the head up to the root's child, head first */
    uint32_t       chain[HAT_CHAIN_MOST];
    hat_anchor_t   anchor;         /* the measure, kept so a new style rebuilds without it */
    float          up[3];
    float          forward[3];
    uint32_t       style_serial;   /* the style the mesh below was built in */
    hat_mesh_t     mesh;
} hat_model_t;

/* The hat for this model, or NULL when it wears none or cannot be read. Per drawn character;
 * every read goes through memory_try_read. A model whose mesh was built in an earlier style is
 * built again here, once, from its kept measure. */
const hat_model_t *hat_cache_find(uintptr_t model);

/* The style every hat is built in from now on. A style equal to the current one changes nothing;
 * any other marks every kept mesh stale. */
void hat_cache_set_style(const hat_style_t *style);

#endif /* SANTA_HATS_HAT_CACHE_H */
