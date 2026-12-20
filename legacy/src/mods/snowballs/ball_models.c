/* ball_models.c: see ball_models.h. */
#include "ball_models.h"

#include "ball_shape.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/model_records.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* More places than a level has models. Two that share one take turns, and only cost the look. */
#define PLACES             128u

#define NODES_MOST         128u
#define VERTICES_MOST      256u

/* A grenade's mesh reaches 0.08 to 0.10 units. A node that holds something a good deal larger is
 * a gun, and a ball that hid it would be one as well. */
#define RADIUS_MOST        0.25f

/* pwrthrm1.baf, pwrgrend.baf and pwrgball.baf hold these, for the shot and for the pickup alike. */
static const char *const GRENADES[] = { "pwrthrm1.3do", "pwrgrend.3do", "pwrgball.3do" };

/* The node names 0x12, 0x13 and 0x15 of the table at 0x004AA448, which the weapon table at
 * 0x004B4CE0 gives the detonator (slot 5), the Gungan energy ball (6) and the grenade (7). */
static const char *const HELD[] = { "gun04", "gun05", "gun07" };

static struct {
    ball_model_t place[PLACES];
    rd_node_t    nodes[NODES_MOST];
    float        points[VERTICES_MOST][3];
} models;

/* Equal without regard to case, `name` ending at `size` if it has no end of its own. */
static bool same_name(const char *name, size_t size, const char *wanted)
{
    size_t i;

    for (i = 0; i < size; ++i) {
        char c = name[i];

        if (c >= 'A' && c <= 'Z') {
            c = (char)(c - 'A' + 'a');
        }
        if (c != wanted[i]) {
            return false;
        }
        if (c == '\0') {
            return true;
        }
    }
    return false;
}

static bool one_of(const char *name, size_t size, const char *const *list, size_t count)
{
    size_t i;

    for (i = 0; i < count; ++i) {
        if (same_name(name, size, list[i])) {
            return true;
        }
    }
    return false;
}

bool ball_models_is_grenade(const char *name, size_t size)
{
    return one_of(name, size, GRENADES, sizeof GRENADES / sizeof GRENADES[0]);
}

bool ball_models_is_held(const char *name, size_t size)
{
    return one_of(name, size, HELD, sizeof HELD / sizeof HELD[0]);
}

/* The slots that can hide node `i`: its own and those of every node above it. */
static void walk_up(const ball_model_t *model, uint32_t i, ball_spot_t *spot)
{
    spot->chain_count = 0;
    while (spot->chain_count < BALL_CHAIN_MOST) {
        uint32_t parent = models.nodes[i].parent;
        uint32_t offset = parent - model->nodes;

        spot->chain[spot->chain_count++] = models.nodes[i].num;
        if (parent < model->nodes || offset % sizeof(rd_node_t) != 0u ||
            offset / sizeof(rd_node_t) >= model->node_count) {
            return;            /* the root, whose parent is 0 */
        }
        i = offset / sizeof(rd_node_t);
    }
}

static void add_spot(ball_model_t *model, const rd_model_t *record, uint32_t i)
{
    ball_spot_t *spot = &model->spot[model->spot_count];
    rd_mesh_t    mesh;
    uint32_t     index = (uint32_t)models.nodes[i].mesh;

    memset(&mesh, 0, sizeof mesh);
    spot->radius = 0.0f;
    if (index >= record->geosets[0].count || models.nodes[i].num >= model->node_count ||
        !memory_try_read(record->geosets[0].meshes + index * sizeof mesh, &mesh, sizeof mesh) ||
        mesh.colour_slot >= RD_COLOUR_SLOTS || mesh.vertex_count == 0u ||
        mesh.vertex_count > VERTICES_MOST ||
        !memory_try_read(mesh.positions, models.points,
                         mesh.vertex_count * sizeof models.points[0]) ||
        !ball_shape_measure((const float (*)[3])models.points, mesh.vertex_count, spot->middle,
                            &spot->radius) ||
        spot->radius > RADIUS_MOST) {
        log_info("model %s: the mesh on node %s is no grenade (%u vertices, radius %.3f), so it "
                 "is left alone", model->name, models.nodes[i].name,
                 (unsigned)mesh.vertex_count, (double)spot->radius);
        return;
    }
    spot->node_num     = models.nodes[i].num;
    spot->mesh         = index;
    spot->colour_slot  = mesh.colour_slot;
    spot->vertex_count = mesh.vertex_count;
    walk_up(model, i, spot);
    ++model->spot_count;
    log_info("model %s: a snowball on node %s, radius %.3f", model->name, models.nodes[i].name,
             (double)spot->radius);
}

static void look_through(ball_model_t *model, const rd_model_t *record)
{
    bool     grenade = ball_models_is_grenade(record->name, sizeof record->name);
    uint32_t i;

    model->spot_count = 0;
    if (model->node_count == 0u || model->node_count > NODES_MOST ||
        !memory_try_read(model->nodes, models.nodes,
                         model->node_count * sizeof models.nodes[0])) {
        return;
    }
    for (i = 0; i < model->node_count && model->spot_count < BALL_SPOTS_MOST; ++i) {
        rd_node_t *node = &models.nodes[i];

        node->name[sizeof node->name - 1u] = '\0';
        if (node->mesh >= 0 && (grenade || ball_models_is_held(node->name, sizeof node->name))) {
            add_spot(model, record, i);
            if (grenade) {
                return;        /* one mesh, one ball */
            }
        }
    }
}

const ball_model_t *ball_models_find(uint32_t address)
{
    ball_model_t *model = &models.place[(address >> 4) % PLACES];
    rd_model_t    record;

    if (address == 0u || !memory_try_read(address, &record, sizeof record)) {
        return NULL;
    }
    record.name[sizeof record.name - 1u] = '\0';
    if (model->model == address && model->nodes == record.nodes &&
        model->node_count == record.node_count &&
        memcmp(model->name, record.name, sizeof record.name) == 0) {
        return model;
    }
    model->model      = address;
    model->nodes      = record.nodes;
    model->node_count = record.node_count;
    memcpy(model->name, record.name, sizeof model->name);
    look_through(model, &record);
    return model;
}
