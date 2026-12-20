/* sleigh_fleet.c: see sleigh_fleet.h. */
#include "sleigh_fleet.h"

#include <math.h>
#include <string.h>

#define PARTS_MOST 7u

typedef struct vehicle {
    const char  *model;
    const char  *body;
    float        low[3];                  /* what the body fills */
    float        high[3];
    const char  *hidden[PARTS_MOST];
    sleigh_cut_t cut;
} vehicle_t;

/* The STAP keeps its rider, who holds the reins. A tank keeps its turret and its gun, so a player
 * still sees where it aims. The taxi keeps its driver. */
static const vehicle_t VEHICLE[SLEIGH_OWN] = {
    [SLEIGH_STAP] = {
        "stap.3do", "stapbody", { -0.26f, -0.26f, -0.47f }, { 0.26f, 0.21f, 0.57f },
        { "support", "turret" },
        { 0.0f, 0.27f, -0.95f, 0.55f, 0.02f, 0.38f, -0.13f, SLEIGH_EMPTY, 0.0f, 0.0f, 0.0f, true,
          { 0.20f, -0.26f, 0.69f } } },
    [SLEIGH_TANK] = {
        "tank.3do", "tankbody", { -1.54f, -2.36f, 0.16f }, { 1.59f, 1.68f, 1.49f },
        { "gunarms", "lforarm", "rforarm" },
        { 0.02f, 1.15f, -2.30f, 1.75f, 0.38f, 1.05f, 0.14f, SLEIGH_PRESENTS, -0.95f, 0.90f, 1.45f,
          false, { 0.0f, 0.0f, 0.0f } } },
    [SLEIGH_TANK_LOW] = {
        "tanklow.3do", "tankbody", { -1.15f, -1.52f, 0.10f }, { 1.20f, 1.53f, 1.03f },
        { "gunarms", "lgun", "rgun" },
        { 0.02f, 0.86f, -1.60f, 1.50f, 0.28f, 0.78f, 0.09f, SLEIGH_PRESENTS, -0.60f, 0.85f, 1.10f,
          false, { 0.0f, 0.0f, 0.0f } } },
    [SLEIGH_TAXI] = {
        "cortaxi.3do", "cortaxi", { -1.32f, -1.89f, -1.81f }, { 1.28f, 2.01f, 1.80f },
        { NULL },
        { 0.0f, 0.85f, -1.75f, 1.80f, -0.10f, 0.48f, -0.45f, SLEIGH_EMPTY, 0.0f, 0.0f, 0.0f,
          true, { 0.12f, 0.85f, 0.58f } } },
    [SLEIGH_MTT] = {
        "mtt.3do", "mtt", { -2.13f, -7.28f, 0.15f }, { 2.12f, 4.94f, 5.48f },
        { "hatch01", "rgun01", "lgun01" },
        { 0.0f, 2.00f, -6.90f, 5.20f, 0.85f, 3.00f, 0.16f, SLEIGH_PRESENTS, -5.40f, 2.70f, 5.30f,
          false, { 0.0f, 0.0f, 0.0f } } },
    [SLEIGH_MTT_LOW] = {
        "mttlow.3do", "mtt", { -1.70f, -5.59f, 0.52f }, { 1.70f, 4.60f, 4.79f },
        { "hatch01", "back01" },
        { 0.0f, 1.60f, -5.40f, 4.50f, 1.10f, 2.80f, 0.52f, SLEIGH_PRESENTS, -4.20f, 2.40f, 4.60f,
          false, { 0.0f, 0.0f, 0.0f } } }
};

/* Its sides hide a player's legs, whose feet are at 0. */
static const sleigh_cut_t OWN = {
    0.0f, 0.27f, -0.56f, 0.66f, 0.04f, 0.38f, 0.0f, SLEIGH_SACK_ABOARD, 0.0f, 0.0f, 0.0f, false,
    { 0.0f, 0.0f, 0.0f }
};

const sleigh_cut_t *sleigh_fleet_cut(sleigh_kind_t kind)
{
    return ((uint32_t)kind < (uint32_t)SLEIGH_OWN) ? &VEHICLE[kind].cut : &OWN;
}

/* A name in a record of `size` characters, which may fill it without a zero at its end. */
static bool same(const char *name, size_t size, const char *wanted)
{
    size_t length = strlen(wanted);

    return length < size && memcmp(name, wanted, length + 1u) == 0;
}

bool sleigh_fleet_may_be(const char *mesh)
{
    static const char START[][4] = {
        { 's', 't', 'a', 'p' }, { 's', 'u', 'p', 'p' }, { 't', 'u', 'r', 'r' },
        { 't', 'a', 'n', 'k' }, { 'g', 'u', 'n', 'a' }, { 'l', 'f', 'o', 'r' },
        { 'r', 'f', 'o', 'r' }, { 'l', 'g', 'u', 'n' }, { 'r', 'g', 'u', 'n' },
        { 'c', 'o', 'r', 't' }, { 'm', 't', 't', '\0' }, { 'h', 'a', 't', 'c' },
        { 'b', 'a', 'c', 'k' }
    };
    size_t i;

    for (i = 0; i < sizeof START / sizeof START[0]; ++i) {
        if (memcmp(mesh, START[i], sizeof START[0]) == 0) {
            return true;
        }
    }
    return false;
}

sleigh_part_t sleigh_fleet_find(const char *model, size_t model_size, const char *mesh,
                                size_t mesh_size, sleigh_kind_t *kind)
{
    uint32_t i;
    uint32_t k;

    for (i = 0; i < (uint32_t)SLEIGH_OWN; ++i) {
        if (!same(model, model_size, VEHICLE[i].model)) {
            continue;
        }
        *kind = (sleigh_kind_t)i;
        if (same(mesh, mesh_size, VEHICLE[i].body)) {
            return SLEIGH_BODY;
        }
        for (k = 0; k < PARTS_MOST && VEHICLE[i].hidden[k] != NULL; ++k) {
            if (same(mesh, mesh_size, VEHICLE[i].hidden[k])) {
                return SLEIGH_HIDDEN;
            }
        }
        return SLEIGH_KEPT;
    }
    return SLEIGH_NOT_OURS;
}

bool sleigh_fleet_shift(sleigh_kind_t kind, const float low[3], const float high[3],
                        float shift[3])
{
    const vehicle_t *v = &VEHICLE[kind];
    int              k;

    for (k = 0; k < 3; ++k) {
        float ours = v->high[k] - v->low[k];

        if (!(fabsf((high[k] - low[k]) - ours) < 0.05f + 0.05f * ours)) {
            return false;
        }
        shift[k] = low[k] - v->low[k];
    }
    return true;
}
