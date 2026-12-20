/* ball_models.c: which models and nodes are a grenade, against the real ball_models.c.
 *
 * The names decide what turns white, so a name that only begins like a grenade's must not match.
 * A hero's model is then made up in memory, the records laid out as the engine's: the grenades in
 * its hands are found, with every node that can hide them, and the gun beside them is not.
 */
#include "unittest.h"

#include "ball_models.h"

#include "common/model_records.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define SIDES 6u

static rd_model_t model;
static rd_node_t  nodes[4];
static rd_mesh_t  meshes[3];
static float      ball[SIDES][3];
static float      gun[SIDES][3];

static uint32_t address(const void *of)
{
    return (uint32_t)(uintptr_t)of;
}

static void six_points(float out[SIDES][3], float reach)
{
    uint32_t i;

    memset(out, 0, SIDES * sizeof out[0]);
    for (i = 0; i < SIDES; ++i) {
        out[i][i / 2u] = (i % 2u == 0u) ? reach : -reach;
    }
}

static void a_mesh(rd_mesh_t *mesh, const float (*points)[3], uint32_t slot)
{
    mesh->positions    = address(points);
    mesh->vertex_count = SIDES;
    mesh->colour_slot  = slot;
}

static void a_node(uint32_t i, const char *name, int32_t mesh, uint32_t parent)
{
    (void)strncpy_s(nodes[i].name, sizeof nodes[i].name, name, _TRUNCATE);
    nodes[i].num    = i;
    nodes[i].mesh   = mesh;
    nodes[i].parent = parent;
}

static void a_hero(const char *name)
{
    memset(&model, 0, sizeof model);
    memset(nodes, 0, sizeof nodes);
    memset(meshes, 0, sizeof meshes);
    six_points(ball, 0.09f);
    six_points(gun, 0.6f);
    a_mesh(&meshes[0], (const float (*)[3])gun, 0u);
    a_mesh(&meshes[1], (const float (*)[3])ball, 1u);
    a_mesh(&meshes[2], (const float (*)[3])gun, 2u);
    a_node(0u, "root", -1, 0u);
    a_node(1u, "gun01", 0, address(&nodes[0]));
    a_node(2u, "gun04", 1, address(&nodes[1]));
    a_node(3u, "gun07", 2, address(&nodes[0]));
    (void)strncpy_s(model.name, sizeof model.name, name, _TRUNCATE);
    model.nodes              = address(nodes);
    model.node_count         = 4u;
    model.geosets[0].count   = 3u;
    model.geosets[0].meshes  = address(meshes);
}

static void test_the_names(void)
{
    ut_section("names");
    ut_check(ball_models_is_grenade("pwrthrm1.3do", 32u) &&
                 ball_models_is_grenade("PWRGREND.3DO", 32u) &&
                 ball_models_is_grenade("pwrgball.3do", 32u), "the three grenades, in any case");
    ut_check(!ball_models_is_grenade("pwrthrm1.3dox", 32u) &&
                 !ball_models_is_grenade("pwrthrm1", 32u) && !ball_models_is_grenade("", 32u),
             "a longer, a shorter and an empty name are none");
    ut_check(!ball_models_is_grenade("pwrthrm1.3do", 6u), "nor is one cut off before its end");
    ut_check(ball_models_is_held("gun04", 32u) && ball_models_is_held("gun05", 32u) &&
                 ball_models_is_held("GUN07", 32u),
             "the three nodes of a hand");
    ut_check(!ball_models_is_held("gun06", 32u) && !ball_models_is_held("gun", 32u),
             "and not the others");
}

static void test_a_hero(void)
{
    const ball_model_t *found;

    ut_section("the hand of a hero");
    a_hero("obiwan.3do");
    found = ball_models_find(address(&model));
    ut_check(found != NULL && found->spot_count == 1u,
             "one grenade: the node whose mesh is as large as a gun is left alone");
    ut_check(found != NULL && found->spot[0].node_num == 2u && found->spot[0].mesh == 1u &&
                 found->spot[0].colour_slot == 1u && found->spot[0].vertex_count == SIDES &&
                 fabsf(found->spot[0].radius - 0.09f) < 0.001f, "with its node, mesh and reach");
    ut_check(found != NULL && found->spot[0].chain_count == 3u &&
                 found->spot[0].chain[0] == 2u && found->spot[0].chain[1] == 1u &&
                 found->spot[0].chain[2] == 0u, "and every node above it, up to the root");
}

static void test_the_grenade_itself(void)
{
    const ball_model_t *found;

    ut_section("a grenade's own model");
    a_hero("pwrthrm1.3do");
    a_mesh(&meshes[0], (const float (*)[3])ball, 0u);
    found = ball_models_find(address(&model));
    ut_check(found != NULL && found->spot_count == 1u && found->spot[0].node_num == 1u,
             "another model at the same address is looked through again, and its first mesh is "
             "the ball whatever its node is called");
    ut_check(ball_models_find(0u) == NULL, "no model, no answer");
}

int main(void)
{
    test_the_names();
    test_a_hero();
    test_the_grenade_itself();
    return ut_summary("which models show a grenade");
}
