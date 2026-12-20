/* present_shape.c: the wrapped box and which pickups get one, against the real presents sources.
 *
 * A present has to hide what is in it on every side, stand on the same ground, stay inside its
 * buffer, and go round the pickups and no other model.
 */
#include "unittest.h"

#include "present_shape.h"
#include "present_wrap.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static solid_vertex_t vertex[PRESENT_VERTICES + 1u];

static uint32_t build(const float low[3], const float high[3])
{
    memset(vertex, 0x5A, sizeof vertex);
    return present_shape_build(low, high, vertex);
}

static void extent(uint32_t count, uint32_t paint, float low[3], float high[3])
{
    uint32_t i;
    int      k;

    for (k = 0; k < 3; ++k) {
        low[k] = 1e9f;
        high[k] = -1e9f;
    }
    for (i = 0; i < count; ++i) {
        for (k = 0; k < 3 && vertex[i].paint == paint; ++k) {
            low[k] = fminf(low[k], vertex[i].position[k]);
            high[k] = fmaxf(high[k], vertex[i].position[k]);
        }
    }
}

/* `low` to `high` is one pickup's mesh. */
static void one(const char *what, const float low[3], const float high[3])
{
    solid_vertex_t untouched;
    uint32_t       count = build(low, high);
    float          from[3];
    float          to[3];
    float          ribbon_from[3];
    float          ribbon_to[3];

    memset(&untouched, 0x5A, sizeof untouched);
    extent(count, PRESENT_PAPER, from, to);
    extent(count, PRESENT_RIBBON, ribbon_from, ribbon_to);
    ut_checkf(count > 0u && count % 3u == 0u && count <= PRESENT_VERTICES &&
                  memcmp(&vertex[PRESENT_VERTICES], &untouched, sizeof untouched) == 0,
              "%s: whole triangles, inside the buffer (%u)", what, (unsigned)count);
    ut_checkf(from[0] < low[0] && from[1] < low[1] && from[2] < low[2] && to[0] > high[0] &&
                  to[1] > high[1] && to[2] > high[2], "%s: the paper covers all of it", what);
    ut_checkf(to[0] - from[0] >= 0.17f && to[1] - from[1] >= 0.17f && to[2] - from[2] >= 0.14f,
              "%s: and it is a box on every side", what);
    ut_checkf(low[2] - from[2] < 0.02f, "%s: standing where the thing stood", what);
    ut_checkf(ribbon_to[2] > to[2] + 0.02f, "%s: with the bow on top", what);
}

static void test_the_boxes(void)
{
    static const float GUN_LOW[3] = { -0.02f, -0.31f, -0.04f };
    static const float GUN_HIGH[3] = { 0.02f, 0.31f, 0.09f };
    static const float FLASK_LOW[3] = { -0.05f, -0.05f, 0.0f };
    static const float FLASK_HIGH[3] = { 0.05f, 0.05f, 0.21f };
    static const float FAR_HIGH[3] = { 9.0f, 0.1f, 0.1f };
    float              broken[3] = { 0.0f, 0.0f, 0.0f };
    uint32_t           bits = 0x7FC00000u;

    ut_section("the box");
    one("a long thin gun", GUN_LOW, GUN_HIGH);
    one("a flask", FLASK_LOW, FLASK_HIGH);
    ut_check(build(GUN_LOW, FAR_HIGH) == 0u, "a thing larger than any pickup gets none");
    ut_check(build(GUN_HIGH, GUN_LOW) == 0u, "nor do ends the wrong way round");
    memcpy(&broken[1], &bits, sizeof bits);
    ut_check(build(GUN_LOW, broken) == 0u, "nor do ends that are no numbers");
}

static present_part_t find(const char *model, const char *mesh, const float (**paint)[3])
{
    char m[32] = { 0 };
    char n[32] = { 0 };

    strcpy_s(m, sizeof m, model);
    strcpy_s(n, sizeof n, mesh);
    return present_wrap_find(m, sizeof m, n, sizeof n, paint);
}

static void test_which_are_wrapped(void)
{
    static const char *const GUN[] = { "pwraid1.3do", "pwrshld1.3do", "pwrblst1.3do",
                                       "pwrrckt.3do", "pwrbaz1.3do", "pwrbiggn.3do" };
    const float (*paint)[3] = NULL;
    const float (*health)[3] = NULL;
    char        full[8] = { 'p', 'w', 'r', 'b', 'a', 'c', 't', 'a' };
    uint32_t    wrong = 0;
    uint32_t    i;

    ut_section("which models are wrapped");
    ut_check(find("pwrbacta.3do", "bottle", &health) == PRESENT_WRAPPED && health != NULL,
             "the small health");
    for (i = 0; i < 6u; ++i) {
        paint = NULL;
        wrong += (find(GUN[i], "pistol", &paint) == PRESENT_WRAPPED && paint != NULL) ? 0u : 1u;
    }
    ut_check(wrong == 0u, "and the six others, by the mesh each has");
    ut_check(find("pwrbacta.3do", "water", &paint) == PRESENT_HIDDEN,
             "a second mesh of one is inside the box");
    (void)find("pwraid1.3do", "pistol", &paint);
    ut_check(paint != health, "the two sorts of health are told apart by their paper");
    ut_check(find("obiwan2.3do", "pistol", &paint) == PRESENT_NONE &&
                 find("pwrblst", "pistol", &paint) == PRESENT_NONE &&
                 find("", "", &paint) == PRESENT_NONE,
             "every other model is left alone");
    ut_check(present_wrap_find(full, sizeof full, full, sizeof full, &paint) == PRESENT_NONE,
             "and a name that fills its record is not read past the end");
}

int main(void)
{
    test_the_boxes();
    test_which_are_wrapped();
    return ut_summary("the presents");
}
