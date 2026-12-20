/* sleigh.c: Santa's sleighs, against the real santa_sleighs/sleigh_shape.c and sleigh_fleet.c.
 *
 * A sleigh has to fit its buffer, stand on its runners, hide what it stands in for and leave the
 * rider, the driver and the gun in sight; and only the six vehicles get one.
 */
#include "unittest.h"

#include "sleigh_fleet.h"
#include "sleigh_shape.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static solid_vertex_t vertex[SLEIGH_VERTICES_MOST + 1u];
static bool           whole;

static uint32_t build(sleigh_kind_t kind)
{
    memset(vertex, 0x5A, sizeof vertex);
    whole = false;
    return sleigh_shape_build(sleigh_fleet_cut(kind), vertex, &whole);
}

static void test_each_fits(void)
{
    uint32_t kind;

    ut_section("every sleigh");
    for (kind = 0; kind < (uint32_t)SLEIGH_KINDS; ++kind) {
        const sleigh_cut_t *cut = sleigh_fleet_cut((sleigh_kind_t)kind);
        uint32_t            count = build((sleigh_kind_t)kind);
        solid_vertex_t      untouched;
        float               low[3] = { 1e9f, 1e9f, 1e9f };
        float               high[3] = { -1e9f, -1e9f, -1e9f };
        uint32_t            bad = 0;
        uint32_t            i;
        int                 k;

        memset(&untouched, 0x5A, sizeof untouched);
        for (i = 0; i < count; ++i) {
            const solid_vertex_t *v = &vertex[i];
            float length = sqrtf(v->normal[0] * v->normal[0] + v->normal[1] * v->normal[1] +
                                 v->normal[2] * v->normal[2]);

            for (k = 0; k < 3; ++k) {
                low[k]  = fminf(low[k], v->position[k]);
                high[k] = fmaxf(high[k], v->position[k]);
            }
            bad += (v->paint >= SLEIGH_PAINTS || !(fabsf(length - 1.0f) < 0.01f)) ? 1u : 0u;
        }
        ut_checkf(whole && count > 0u && count % 3u == 0u &&
                      memcmp(&vertex[SLEIGH_VERTICES_MOST], &untouched, sizeof untouched) == 0,
                  "sleigh %u: whole triangles, inside the buffer (%u)", (unsigned)kind,
                  (unsigned)count);
        ut_checkf(bad == 0u, "sleigh %u: every corner has a paint and a direction",
                  (unsigned)kind);
        ut_checkf(fabsf(low[2] - cut->ground) < 0.1f * (cut->rail - cut->bottom),
                  "sleigh %u: it stands on its runners", (unsigned)kind);
        ut_checkf(fabsf(low[0] + high[0] - 2.0f * cut->middle) < 0.02f * cut->half &&
                      high[0] - low[0] < 2.5f * cut->half,
                  "sleigh %u: the same on both sides, and no wider than it was cut",
                  (unsigned)kind);
        ut_checkf(low[1] < cut->back && high[1] > cut->front, "sleigh %u: its whole length",
                  (unsigned)kind);
    }
}

/* Nothing of the load may show through the floor or the sides. */
static void test_the_load(void)
{
    static const sleigh_kind_t LOADED[] = { SLEIGH_TANK, SLEIGH_TANK_LOW, SLEIGH_MTT,
                                            SLEIGH_MTT_LOW };
    uint32_t i;
    uint32_t k;

    ut_section("the presents");
    for (i = 0; i < 4u; ++i) {
        const sleigh_cut_t *cut = sleigh_fleet_cut(LOADED[i]);
        uint32_t            count = build(LOADED[i]);
        uint32_t            out = 0;
        uint32_t            seen = 0;

        for (k = 0; k < count; ++k) {
            const solid_vertex_t *v = &vertex[k];

            if (v->paint != SLEIGH_BLUE) {
                continue;                    /* only presents are blue */
            }
            ++seen;
            out += (fabsf(v->position[0] - cut->middle) > cut->half * 0.95f ||
                    v->position[2] < cut->bottom || v->position[2] > cut->load_top ||
                    v->position[1] < cut->load_back || v->position[1] > cut->load_front) ? 1u : 0u;
        }
        ut_checkf(seen > 0u && out == 0u, "load %u lies inside its sleigh", (unsigned)i);
    }
}

static sleigh_part_t find(const char *model, const char *mesh, sleigh_kind_t *kind)
{
    char m[36] = { 0 };
    char n[32] = { 0 };

    strcpy_s(m, sizeof m, model);
    strcpy_s(n, sizeof n, mesh);
    return sleigh_fleet_find(m, sizeof m, n, sizeof n, kind);
}

static void test_the_parts(void)
{
    static const struct {
        const char   *model;
        const char   *mesh;
        sleigh_part_t part;
        sleigh_kind_t kind;
    } PART[] = {
        { "stap.3do", "stapbody", SLEIGH_BODY, SLEIGH_STAP },
        { "stap.3do", "support", SLEIGH_HIDDEN, SLEIGH_STAP },
        { "stap.3do", "turret", SLEIGH_HIDDEN, SLEIGH_STAP },
        { "stap.3do", "rforarm", SLEIGH_KEPT, SLEIGH_STAP },
        { "stap.3do", "backpack", SLEIGH_KEPT, SLEIGH_STAP },
        { "tank.3do", "tankbody", SLEIGH_BODY, SLEIGH_TANK },
        { "tank.3do", "rforarm", SLEIGH_HIDDEN, SLEIGH_TANK },
        { "tank.3do", "turret", SLEIGH_KEPT, SLEIGH_TANK },
        { "tank.3do", "gun", SLEIGH_KEPT, SLEIGH_TANK },
        { "tanklow.3do", "tankbody", SLEIGH_BODY, SLEIGH_TANK_LOW },
        { "tanklow.3do", "gunbarrel", SLEIGH_KEPT, SLEIGH_TANK_LOW },
        { "cortaxi.3do", "cortaxi", SLEIGH_BODY, SLEIGH_TAXI },
        { "cortaxi.3do", "head", SLEIGH_KEPT, SLEIGH_TAXI },
        { "mtt.3do", "mtt", SLEIGH_BODY, SLEIGH_MTT },
        { "mtt.3do", "hatch01", SLEIGH_HIDDEN, SLEIGH_MTT },
        { "mttlow.3do", "back01", SLEIGH_HIDDEN, SLEIGH_MTT_LOW }
    };
    sleigh_kind_t kind = SLEIGH_OWN;
    size_t        i;

    ut_section("what becomes of each part");
    for (i = 0; i < sizeof PART / sizeof PART[0]; ++i) {
        ut_checkf(find(PART[i].model, PART[i].mesh, &kind) == PART[i].part &&
                      kind == PART[i].kind, "%s of %s", PART[i].mesh, PART[i].model);
        if (PART[i].part > SLEIGH_KEPT) {
            ut_checkf(sleigh_fleet_may_be(PART[i].mesh), "and \"%s\" is looked at",
                      PART[i].mesh);
        }
    }
    ut_check(find("obiwan.3do", "rforarm", &kind) == SLEIGH_NOT_OURS &&
                 find("stap2.3do", "stapbody", &kind) == SLEIGH_NOT_OURS &&
                 find("stap", "stapbody", &kind) == SLEIGH_NOT_OURS, "no other model has one");
    ut_check(!sleigh_fleet_may_be("head") && !sleigh_fleet_may_be("chest"),
             "most parts cost one look at their name");
}

static void test_the_shift(void)
{
    /* The STAP's body as its own file has it. */
    static const float LOW[3] = { -0.64f, -0.34f, -0.19f };
    static const float HIGH[3] = { -0.11f, 0.13f, 0.85f };
    static const float LARGE[3] = { 0.40f, 0.13f, 0.85f };
    float              broken[3] = { 0.0f, 0.0f, 0.0f };
    float              shift[3] = { 0.0f, 0.0f, 0.0f };
    uint32_t           bits = 0x7FC00000u;

    ut_section("from the body to the sleigh");
    ut_check(sleigh_fleet_shift(SLEIGH_STAP, LOW, HIGH, shift) &&
                 fabsf(shift[0] + 0.38f) < 0.01f && fabsf(shift[1] + 0.08f) < 0.01f &&
                 fabsf(shift[2] - 0.28f) < 0.01f, "the sleigh goes where the body is");
    ut_check(!sleigh_fleet_shift(SLEIGH_STAP, LOW, LARGE, shift),
             "a body of another size gets none");
    memcpy(&broken[1], &bits, sizeof bits);
    ut_check(!sleigh_fleet_shift(SLEIGH_STAP, LOW, broken, shift),
             "nor does one whose size is no number");
}

/* The player is 0.8 tall with the feet at 0, and the hips at 0.5. */
static void test_the_players_own(void)
{
    const sleigh_cut_t *cut = sleigh_fleet_cut(SLEIGH_OWN);

    ut_section("the player's own");
    ut_check(cut->back < -0.3f && cut->front > 0.3f && cut->half > 0.2f,
             "there is room to stand in it");
    ut_check(cut->rail > 0.3f && cut->rail < 0.5f, "it hides the legs and nothing above the hips");
    ut_check(cut->bottom < 0.06f && fabsf(cut->ground) < 0.01f, "and it stands on the floor");
}

int main(void)
{
    test_each_fits();
    test_the_load();
    test_the_parts();
    test_the_shift();
    test_the_players_own();
    return ut_summary("the sleighs");
}
