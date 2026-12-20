/* hat_cache.c: see hat_cache.h. */
#include "hat_cache.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/text.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Models kept at once. A level holds a few dozen; when every slot is taken the oldest measured
 * is measured over. */
#define CACHE_SLOTS 64u

/* The census's largest model has 48 nodes. */
#define NODES_MOST 64u

/* How many models a session describes in the log: one line each when it is first measured. */
#define REPORTS_MOST 200u

static hat_model_t   slots[CACHE_SLOTS];
static uint32_t      used;
static uint32_t      next_reuse;
static uint32_t      reports;
static rd_node_t nodes[NODES_MOST];
static hat_style_t   style = { HAT_SIZE_STANDARD, HAT_FOLD_STANDARD, HAT_FLOP_STANDARD,
                               HAT_BOBBLE_STANDARD };
static uint32_t      style_serial;
static float         head[HAT_HEAD_MOST_VERTICES][3];

/* The model's name, terminated, for the log. */
static void model_name(const rd_model_t *header, char out[sizeof header->name + 1])
{
    memcpy(out, header->name, sizeof header->name);
    out[sizeof header->name] = '\0';
}

static void report(const hat_model_t *m, const char *what)
{
    char name[sizeof m->header.name + 1];

    if (reports >= REPORTS_MOST) {
        return;
    }
    ++reports;
    model_name(&m->header, name);
    log_info("model %s at %08X: %s", name, (unsigned)m->model, what);
}

/* The index of the node record `address` names in the array read from `base`, or `count` when it
 * names none of them. */
static uint32_t node_index(uint32_t address, uint32_t base, uint32_t count)
{
    uint32_t offset = address - base;

    if (address < base || offset % sizeof(rd_node_t) != 0u ||
        offset / sizeof(rd_node_t) >= count) {
        return count;
    }
    return offset / (uint32_t)sizeof(rd_node_t);
}

/* The head, its chain up to the root and the rest rotations along it, root first. */
static bool read_chain(hat_model_t *m, uint32_t head_index, float (*rest)[12], uint32_t *depth)
{
    const rd_model_t *h = &m->header;
    uint32_t              at = head_index;
    uint32_t              path[HAT_CHAIN_MOST];
    uint32_t              n = 0;
    uint32_t              i;

    while (at < h->node_count && n < HAT_CHAIN_MOST) {
        path[n++] = at;
        if (nodes[at].parent == 0u) {
            break;
        }
        at = node_index(nodes[at].parent, h->nodes, h->node_count);
    }
    if (n == 0u || at >= h->node_count || nodes[at].parent != 0u) {
        return false;
    }
    /* Every node but the root gates the subtree under it (rdThing_buildWorldMatrices tests a
     * child's hidden slot before it recurses, 0x004852B3), so all of them are tested. */
    m->chain_count = n - 1u;
    for (i = 0; i + 1u < n; ++i) {
        m->chain[i] = nodes[path[i]].num;
    }
    for (i = 0; i < n; ++i) {
        memcpy(rest[i], nodes[path[n - 1u - i]].bind, sizeof rest[i]);
    }
    *depth = n;
    return true;
}

/* The head mesh of the model's own geoset, its vertices into `head`. Every model in the retail
 * archive with a head has exactly one geoset, so the thing's own choice (+0x134, read at
 * 0x0041000E) has nothing else to pick there. */
static bool read_head_mesh(hat_model_t *m, const rd_node_t *node)
{
    const rd_model_t  *h = &m->header;
    uint32_t               set = h->default_geoset;
    const rd_geoset_t *geoset;
    rd_mesh_t          mesh;

    if (set >= h->geoset_count || set >= 4u) {
        set = 0;
    }
    geoset = &h->geosets[set];
    if (node->mesh < 0 || (uint32_t)node->mesh >= geoset->count ||
        !memory_try_read(geoset->meshes + (uint32_t)node->mesh * sizeof mesh, &mesh,
                         sizeof mesh) ||
        mesh.geometry_mode == 0u || mesh.colour_slot >= RD_COLOUR_SLOTS ||
        mesh.vertex_count == 0u || mesh.vertex_count > HAT_HEAD_MOST_VERTICES ||
        !memory_try_read(mesh.positions, head, mesh.vertex_count * sizeof head[0])) {
        return false;
    }
    m->head_mesh     = (uint32_t)node->mesh;
    m->colour_slot   = mesh.colour_slot;
    m->head_vertices = mesh.vertex_count;
    return true;
}

/* Finds the head and builds the hat. Answers false with the model marked as wearing none. */
static bool measure(hat_model_t *m)
{
    static float          rest[HAT_CHAIN_MOST][12];
    const rd_model_t *h = &m->header;
    hat_anchor_t          anchor;
    float                 up[3];
    float                 forward[3];
    uint32_t              depth = 0;
    uint32_t              i;

    m->wears = false;
    if (h->node_count == 0u || h->node_count > NODES_MOST ||
        !memory_try_read(h->nodes, nodes, h->node_count * sizeof nodes[0])) {
        return false;
    }
    i = 0;
    while (i < h->node_count && !hat_node_is_head(nodes[i].name, sizeof nodes[i].name)) {
        ++i;
    }
    if (i == h->node_count) {
        return false;   /* no head: a prop, a door, a weapon; not worth a line */
    }
    m->head_node = h->nodes + i * (uint32_t)sizeof nodes[0];
    m->head_num  = nodes[i].num;
    if (!hat_model_wears(h->name, sizeof h->name)) {
        report(m, "on the skip list, no hat");
        return false;
    }
    if (!read_chain(m, i, rest, &depth) || !hat_axes(rest, depth, up, forward) ||
        !read_head_mesh(m, &nodes[i]) ||
        !hat_anchor_from_head(head, m->head_vertices, up, &anchor) ||
        !hat_build(&anchor, up, forward, &style, &m->mesh)) {
        report(m, "the head could not be measured, no hat");
        return false;
    }
    m->wears        = true;
    m->anchor       = anchor;
    m->style_serial = style_serial;
    memcpy(m->up, up, sizeof m->up);
    memcpy(m->forward, forward, sizeof m->forward);
    {
        char line[160];

        (void)text_format(line, sizeof line, "a hat on node %u (mesh %u, %u vertices, %u nodes "
                          "to the root), head height %.3f, hat radius %.3f, up (%.2f, %.2f, "
                          "%.2f)", (unsigned)m->head_num, (unsigned)m->head_mesh,
                          (unsigned)m->head_vertices, (unsigned)depth, (double)anchor.height,
                          (double)anchor.radius, (double)up[0], (double)up[1], (double)up[2]);
        report(m, line);
    }
    return true;
}

/* The slot that holds `model`, or the one to measure it into. */
static hat_model_t *slot_for(uintptr_t model, bool *found)
{
    uint32_t i;

    for (i = 0; i < used; ++i) {
        if (slots[i].model == model) {
            *found = true;
            return &slots[i];
        }
    }
    *found = false;
    if (used < CACHE_SLOTS) {
        return &slots[used++];
    }
    i = next_reuse;
    next_reuse = (next_reuse + 1u) % CACHE_SLOTS;
    return &slots[i];
}

/* The record still says what it said when the hat was built, and the head is still the head. */
static bool still_same(const hat_model_t *m, const rd_model_t *header)
{
    char name[5];

    if (memcmp(&m->header, header, sizeof *header) != 0) {
        return false;
    }
    if (!m->wears) {
        return true;
    }
    return memory_try_read(m->head_node, name, sizeof name) &&
           hat_node_is_head(name, sizeof name);
}

const hat_model_t *hat_cache_find(uintptr_t model)
{
    rd_model_t header;
    hat_model_t   *m;
    bool           found;

    if (model == 0u || !memory_try_read(model, &header, sizeof header)) {
        return NULL;
    }
    m = slot_for(model, &found);
    if (!found || !still_same(m, &header)) {
        memset(m, 0, offsetof(hat_model_t, mesh));
        m->model  = model;
        m->header = header;
        (void)measure(m);
    } else if (m->wears && m->style_serial != style_serial) {
        /* The measure stands; only the mesh is built again, in the style now in force. */
        m->wears        = hat_build(&m->anchor, m->up, m->forward, &style, &m->mesh);
        m->style_serial = style_serial;
    }
    return m->wears ? m : NULL;
}

void hat_cache_set_style(const hat_style_t *wanted)
{
    hat_style_t next = *wanted;

    hat_style_clamp(&next);
    if (memcmp(&next, &style, sizeof style) != 0) {
        style = next;
        ++style_serial;
    }
}
