/* snowman.c: the snowman's triangles and where they stand, against the real snowmen sources.
 *
 * He has to stand on the floor, be about as tall as the player, fit his buffer near and far, and
 * wear every paint. The spots have to be in the levels that have snow, apart from each other, and
 * refused when the floor corner they name lies somewhere else.
 */
#include "unittest.h"

#include "snowman_shape.h"
#include "snowman_spots.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static solid_vertex_t vertex[SNOWMAN_VERTICES_MOST + 1u];

static uint32_t one(bool near, const char *what)
{
    solid_vertex_t untouched;
    bool           whole = false;
    uint32_t       worn[SNOWMAN_PAINTS] = { 0 };
    uint32_t       wrong = 0;
    uint32_t       count;
    uint32_t       i;
    float          low = 1e9f;
    float          high = -1e9f;
    float          front = -1e9f;
    float          back = 1e9f;

    memset(&untouched, 0x5A, sizeof untouched);
    memset(vertex, 0x5A, sizeof vertex);
    count = snowman_shape_build(near, vertex, &whole);
    ut_checkf(whole && count > 0u && count % 3u == 0u && count <= SNOWMAN_VERTICES_MOST &&
                  memcmp(&vertex[SNOWMAN_VERTICES_MOST], &untouched, sizeof untouched) == 0,
              "%s: all of him fits (%u corners)", what, (unsigned)count);
    for (i = 0; i < count; ++i) {
        const solid_vertex_t *v = &vertex[i];
        float                 n = sqrtf(v->normal[0] * v->normal[0] + v->normal[1] * v->normal[1] +
                                        v->normal[2] * v->normal[2]);

        if (v->paint >= SNOWMAN_PAINTS || fabsf(n - 1.0f) > 0.01f) {
            ++wrong;
            continue;
        }
        ++worn[v->paint];
        low = fminf(low, v->position[2]);
        high = fmaxf(high, v->position[2]);
        front = (v->paint == SNOWMAN_CARROT) ? fmaxf(front, v->position[0]) : front;
        back = fminf(back, v->position[0]);
    }
    ut_checkf(wrong == 0u, "%s: every corner has a paint and a normal", what);
    ut_checkf(low < 0.0f && low > -0.05f && high > 0.75f && high < 0.85f,
              "%s: from just under the floor to %.2f", what, (double)high);
    ut_checkf(worn[SNOWMAN_SNOW] > 0u && worn[SNOWMAN_COAL] > 0u && worn[SNOWMAN_CARROT] > 0u &&
                  worn[SNOWMAN_WOOD] > 0u && worn[SNOWMAN_SCARF] > 0u,
              "%s: snow, coal, carrot, twigs and scarf", what);
    ut_checkf(front > 0.18f && back < -0.15f, "%s: with the nose to the front", what);
    return count;
}

static void test_the_shape(void)
{
    uint32_t near;

    ut_section("the snowman");
    near = one(true, "near");
    ut_check(one(false, "far") * 2u < near, "the far one has less than half the triangles");
}

static void test_the_spots(void)
{
    static const char *const SNOWY[] = { "swamp", "queen", "espa", "race", "maul", "bigcity",
                                         "garden", "assault" };
    static const char *const NONE[] = { "fedship", "gunga", "final", "", "ESPA", "mymod" };
    uint32_t level;
    uint32_t count;
    uint32_t wrong = 0;
    uint32_t i;
    uint32_t k;

    ut_section("where they stand");
    for (level = 0; level < 8u; ++level) {
        const snowman_spot_t *spots = snowman_spots_of(SNOWY[level], &count);
        uint32_t              close = 0;

        ut_checkf(spots != NULL && count >= 20u && count <= 40u, "%s has %u", SNOWY[level],
                  (unsigned)count);
        for (i = 0; spots != NULL && i < count; ++i) {
            close += (spots[i].turn < 360u && spots[i].corner > 0u) ? 0u : 1u;
            for (k = i + 1u; k < count; ++k) {
                close += (fabsf(spots[i].at[2] - spots[k].at[2]) < 4.0f &&
                          hypotf(spots[i].at[0] - spots[k].at[0],
                                 spots[i].at[1] - spots[k].at[1]) < 8.9f) ? 1u : 0u;
            }
        }
        ut_checkf(close == 0u, "%s: none next to another on the same floor", SNOWY[level]);
    }
    for (i = 0; i < 6u; ++i) {
        count = 7u;
        wrong += (snowman_spots_of(NONE[i], &count) == NULL && count == 0u) ? 0u : 1u;
    }
    ut_check(wrong == 0u, "the three without snow, and a level that is not the game's, have none");
}

static void test_the_corner(void)
{
    static const snowman_spot_t SPOT = { { 10.0f, 20.0f, 3.0f }, 90u, 5u };
    const float                 beside[3] = { 10.3f, 19.7f, 3.0f };
    const float                 higher[3] = { 10.3f, 19.7f, 3.4f };
    const float                 away[3] = { 14.0f, 20.0f, 3.0f };
    float                       broken[3] = { 0.0f, 20.0f, 3.0f };
    uint32_t                    bits = 0x7FC00000u;

    ut_section("the floor corner beside him");
    ut_check(snowman_spot_fits(&SPOT, beside), "the one he was placed by");
    ut_check(!snowman_spot_fits(&SPOT, higher) && !snowman_spot_fits(&SPOT, away),
             "one at another height or somewhere else is another level's");
    memcpy(&broken[0], &bits, sizeof bits);
    ut_check(!snowman_spot_fits(&SPOT, broken), "and so is one that is no number");
}

int main(void)
{
    test_the_shape();
    test_the_spots();
    test_the_corner();
    return ut_summary("the snowmen");
}
