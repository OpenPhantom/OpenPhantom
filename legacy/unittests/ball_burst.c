/* ball_burst.c: the burst of snow, against the real ball_burst.c.
 *
 * A burst has to live its time and no longer, stand still when no time passes, give way when the
 * pool is full, stay inside the buffer it is built in, and leave out what is behind the eye,
 * against it or lost in the fog. The world here is a camera at the origin looking along +y.
 */
#include "unittest.h"

#include "ball_burst.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static const float WHITE[3] = { 1.0f, 1.0f, 1.0f };
static const float AHEAD[3] = { 0.0f, 6.0f, 0.0f };

static world_tl_vertex_t vertices[BALL_BURST_VERTICES + 1u];
static world_tl_vertex_t again[BALL_BURST_VERTICES + 1u];

static float not_a_number(void)
{
    uint32_t bits = 0x7FC00000u;
    float    value;

    memcpy(&value, &bits, sizeof value);
    return value;
}

static world_view_t plain_view(void)
{
    static const float LOOK_ALONG_Y[12] = { 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0 };
    world_view_t       view;

    memset(&view, 0, sizeof view);
    memcpy(view.m, LOOK_ALONG_Y, sizeof view.m);
    view.focal       = 500.0f;
    view.centre_x    = 320.0f;
    view.centre_y    = 240.0f;
    view.z_scale     = 0.5f;
    view.z_greater   = true;
    view.clip_right  = 640.0f;
    view.clip_bottom = 480.0f;
    return view;
}

static uint32_t brightest(uint32_t count)
{
    uint32_t most = 0;
    uint32_t i;

    for (i = 0; i < count; ++i) {
        uint32_t alpha = vertices[i].diffuse >> 24;

        most = (alpha > most) ? alpha : most;
    }
    return most;
}

/* The widest the burst reaches from the middle of the screen, in pixels. */
static float reach(uint32_t count)
{
    float    most = 0.0f;
    uint32_t i;

    for (i = 0; i < count; ++i) {
        most = fmaxf(most, fabsf(vertices[i].sx - 320.0f));
    }
    return most;
}

static void test_life(void)
{
    ball_bursts_t bursts;
    world_view_t  view = plain_view();
    uint32_t      young;
    uint32_t      count;
    float         young_reach;

    ut_section("one burst from start to end");
    memset(&bursts, 0, sizeof bursts);
    ut_check(!ball_burst_any(&bursts), "nothing is in the air at first");
    ball_burst_start(&bursts, AHEAD, WHITE, 1.0f);
    ut_check(ball_burst_any(&bursts), "a snowball that goes off leaves a burst");
    memset(vertices, 0x5A, sizeof vertices);
    memcpy(again, vertices, sizeof again);
    count = ball_burst_build(&bursts.burst[0], &view, vertices);
    ut_check(count == BALL_BURST_VERTICES, "every piece in front of the camera is drawn");
    ut_check(memcmp(&vertices[BALL_BURST_VERTICES], &again[BALL_BURST_VERTICES],
                    sizeof again[0]) == 0, "and nothing past the end of the buffer is written");
    young       = brightest(count);
    young_reach = reach(count);

    ball_burst_step(&bursts, 0.0f);
    ball_burst_step(&bursts, not_a_number());
    ut_check(ball_burst_build(&bursts.burst[0], &view, again) == count &&
                 memcmp(vertices, again, count * sizeof again[0]) == 0,
             "with no time passing, in the pause, it stands still");

    ball_burst_step(&bursts, 1.0f);
    count = ball_burst_build(&bursts.burst[0], &view, vertices);
    ut_check(count > 0u && brightest(count) < young, "a second on it has faded");
    ut_check(reach(count) > 2.0f * young_reach, "and spread out");
    ball_burst_step(&bursts, BALL_BURST_SECONDS);
    ut_check(!ball_burst_any(&bursts) &&
                 ball_burst_build(&bursts.burst[0], &view, vertices) == 0u,
             "past its time it is gone and draws nothing");
}

static void test_colour(void)
{
    static const float DARK[3] = { 0.0f, 0.0f, 0.0f };
    static const float WARM[3] = { 1.0f, 0.5f, 0.4f };
    ball_bursts_t      bursts;

    ut_section("the light it bursts in");
    memset(&bursts, 0, sizeof bursts);
    ball_burst_start(&bursts, AHEAD, WHITE, 1.0f);
    ball_burst_start(&bursts, AHEAD, DARK, 1.0f);
    ball_burst_start(&bursts, AHEAD, WARM, 1.0f);
    ut_check(bursts.burst[0].rgb == 0xF8F8F8u, "in full light it is white");
    ut_check((bursts.burst[1].rgb & 0xFFu) >= 80u, "in the dark it can still be seen");
    ut_check((bursts.burst[2].rgb >> 16) > (bursts.burst[2].rgb & 0xFFu),
             "and a warm light warms it");
    ut_check(bursts.burst[0].seed != bursts.burst[1].seed, "no two bursts are alike");
}

static void test_pool(void)
{
    ball_bursts_t bursts;
    const float   nowhere[3] = { 0.0f, not_a_number(), 0.0f };
    const float   newest[3] = { 7.0f, 7.0f, 7.0f };
    uint32_t      live = 0;
    uint32_t      i;

    ut_section("more bursts than there is room for");
    memset(&bursts, 0, sizeof bursts);
    ball_burst_start(&bursts, nowhere, WHITE, 1.0f);
    ut_check(!ball_burst_any(&bursts), "a place that is not a number starts nothing");
    for (i = 0; i < BALL_BURST_MOST; ++i) {
        ball_burst_start(&bursts, AHEAD, WHITE, 1.0f);
        ball_burst_step(&bursts, 0.01f);
    }
    ball_burst_start(&bursts, newest, WHITE, 1.0f);
    for (i = 0; i < BALL_BURST_MOST; ++i) {
        live += bursts.burst[i].live ? 1u : 0u;
    }
    ut_check(live == BALL_BURST_MOST, "the pool is full and no fuller");
    ut_check(bursts.burst[0].origin[0] == 7.0f && bursts.burst[0].age == 0.0f,
             "and the newest took the oldest one's place");
}

static void test_left_out(void)
{
    static const float BEHIND[3] = { 0.0f, -6.0f, 0.0f };
    static const float CLOSE[3] = { 0.0f, 0.3f, 0.0f };
    ball_bursts_t      bursts;
    world_view_t       view = plain_view();
    uint32_t           count;
    uint32_t           i;
    uint32_t           bad = 0;

    ut_section("what is not drawn");
    memset(&bursts, 0, sizeof bursts);
    ball_burst_start(&bursts, BEHIND, WHITE, 1.0f);
    ball_burst_start(&bursts, CLOSE, WHITE, 1.0f);
    ball_burst_start(&bursts, AHEAD, WHITE, 1.0f);
    ut_check(ball_burst_build(&bursts.burst[0], &view, vertices) == 0u,
             "a burst behind the camera");
    ut_check(ball_burst_build(&bursts.burst[1], &view, vertices) == 0u,
             "one against the camera, which would fill the screen");
    view.vertex_fog = true;
    view.fog_near   = 1.0f;
    view.fog_far    = 3.0f;
    view.fog_span   = 2.0f;
    view.fog_peak   = 255.0f;
    ut_check(ball_burst_build(&bursts.burst[2], &view, vertices) == 0u,
             "and one past the end of the fog");
    view.vertex_fog = false;
    ball_burst_step(&bursts, 0.5f);
    count = ball_burst_build(&bursts.burst[2], &view, vertices);
    for (i = 0; i < count; ++i) {
        bad += (isfinite(vertices[i].sx) && isfinite(vertices[i].sy) &&
                vertices[i].sz >= 0.0f && vertices[i].sz <= 1.0f) ? 0u : 1u;
    }
    ut_check(count > 0u && count % 3u == 0u && bad == 0u,
             "what is drawn is whole triangles at finite places inside the depth range");
}

int main(void)
{
    test_life();
    test_colour();
    test_pool();
    test_left_out();
    return ut_summary("the burst of snow");
}
