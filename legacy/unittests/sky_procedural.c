/* sky_procedural.c: the made sky, checked without a camera or a level.
 *
 * Five things decide whether it can be shown to a player. The faces have to meet without a line,
 * which comes down to each edge texel being one direction worked out the same way from both sides.
 * The horizon has to be the fog colour when that is known, or every distant wall is outlined
 * against the sky. The same request has to give the same sky, because the panel offers a number
 * and a player expects that number back. The list of styles has to be the one the panel shows. And
 * the reach has to bring the sky down as far as it says, and no further.
 */
#include "unittest.h"

#include "sky_cube.h"
#include "sky_data.h"
#include "sky_procedural.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define SIDE   SKY_PROCEDURAL_SIDE
#define BORDER (4u * (SIDE - 1u))

static const char *const NAMES[] = {
    "Clear day", "Golden hour", "Sunset", "Starry night",
    "Overcast", "Storm clouds", "Twin suns", "Alien dusk",
};

/* Every texel on the rim of every face: where it is, its direction and its colour. */
static struct {
    uint32_t x;
    uint32_t y;
    float    at[3];
    uint32_t colour;
} rim[SKY_FACE_COUNT][BORDER];

static sky_procedural_request_t request_for(uint32_t style, uint32_t variation, bool fog_known,
                                            uint32_t fog_rgb)
{
    sky_procedural_request_t request;

    memset(&request, 0, sizeof request);
    request.style = style;
    request.variation = variation;
    request.fog_known = fog_known;
    request.fog_rgb = fog_rgb;
    return request;
}

/* The rim walked clockwise from the top left, each corner once. */
static void rim_texel(uint32_t index, uint32_t *x, uint32_t *y)
{
    const uint32_t last = SIDE - 1u;
    uint32_t       along = index % last;

    switch (index / last) {
    case 0:  *x = along;        *y = 0u;           break;
    case 1:  *x = last;         *y = along;        break;
    case 2:  *x = last - along; *y = last;         break;
    default: *x = 0u;           *y = last - along; break;
    }
}

static void fill_rim(const sky_procedural_request_t *request)
{
    const float step = 1.0f / (float)(SIDE - 1u);
    uint32_t    face;
    uint32_t    i;

    for (face = 0; face < (uint32_t)SKY_FACE_COUNT; ++face) {
        for (i = 0; i < BORDER; ++i) {
            rim_texel(i, &rim[face][i].x, &rim[face][i].y);
            sky_cube_direction((sky_face_t)face, (float)rim[face][i].x * step,
                               (float)rim[face][i].y * step, rim[face][i].at);
            rim[face][i].colour = sky_procedural_colour(request, rim[face][i].at);
        }
    }
}

static bool same_direction(const float *a, const float *b)
{
    return fabsf(a[0] - b[0]) < 1.0e-5f && fabsf(a[1] - b[1]) < 1.0e-5f &&
           fabsf(a[2] - b[2]) < 1.0e-5f;
}

/* Every pair of faces: how many rim texels of the first are a rim texel of the second, and how
 * many of those disagree on colour. Answers how many pairs share a whole edge. */
static uint32_t check_edges(const char *style, uint32_t *mismatches, uint32_t *short_edges)
{
    uint32_t edges = 0;
    uint32_t a;
    uint32_t b;
    uint32_t i;
    uint32_t j;

    for (a = 0; a < (uint32_t)SKY_FACE_COUNT; ++a) {
        for (b = a + 1u; b < (uint32_t)SKY_FACE_COUNT; ++b) {
            uint32_t shared = 0;

            for (i = 0; i < BORDER; ++i) {
                for (j = 0; j < BORDER; ++j) {
                    if (same_direction(rim[a][i].at, rim[b][j].at)) {
                        ++shared;
                        *mismatches += (rim[a][i].colour != rim[b][j].colour) ? 1u : 0u;
                    }
                }
            }
            if (shared == SIDE) {
                ++edges;
            } else if (shared != 0u) {
                ++*short_edges;
                ut_checkf(0, "%s: faces %u and %u share %u texels, not a whole edge", style,
                          (unsigned)a, (unsigned)b, (unsigned)shared);
            }
        }
    }
    return edges;
}

static bool differs_by_at_most(uint32_t a, uint32_t b, int32_t most)
{
    uint32_t shift;

    for (shift = 0; shift < 32u; shift += 8u) {
        int32_t gap = (int32_t)((a >> shift) & 0xFFu) - (int32_t)((b >> shift) & 0xFFu);

        if (gap > most || gap < -most) {
            return false;
        }
    }
    return true;
}

static void check_names(void)
{
    uint32_t style;
    uint32_t sky_count = sky_procedural_style_count();

    ut_section("the styles the panel lists");
    ut_check(sky_count == 8u, "there are eight styles");
    for (style = 1u; style <= 8u; ++style) {
        const char *name = sky_procedural_style_name(style);

        ut_checkf(name != NULL && strcmp(name, NAMES[style - 1u]) == 0,
                  "style %u is called \"%s\"", (unsigned)style, NAMES[style - 1u]);
        ut_checkf(name != NULL && strlen(name) <= 22u,
                  "style %u's name fits the panel's 22 characters", (unsigned)style);
    }
    ut_check(sky_procedural_style_name(SKY_PROCEDURAL_NONE) == NULL,
             "0 is the level's own sky, not a style, and has no name");
    ut_check(sky_procedural_style_name(9u) == NULL, "nor does a number past the last style");
}

static void check_build(void)
{
    sky_procedural_request_t request = request_for(1u, 7u, false, 0u);
    sky_procedural_request_t other = request_for(1u, 8u, false, 0u);
    sky_data_t               sky;
    sky_data_t               again;
    bool                     whole = true;
    bool                     opaque = true;
    bool                     same = true;
    bool                     differ = false;
    uint32_t                 face;
    uint32_t                 i;

    ut_section("a whole sky");
    ut_check(sky_procedural_build(&request, &sky), "a style that exists builds");
    ut_check(sky_procedural_build(&request, &again), "and builds again");
    for (face = 0; face < (uint32_t)SKY_FACE_COUNT; ++face) {
        whole = whole && sky.face[face].pixels != NULL && sky.face[face].width == SIDE &&
                sky.face[face].height == SIDE;
        for (i = 0; whole && i < SIDE * SIDE; ++i) {
            opaque = opaque && (sky.face[face].pixels[i] >> 24) == 0xFFu;
        }
        same = same && whole &&
               memcmp(sky.face[face].pixels, again.face[face].pixels, SIDE * SIDE * 4u) == 0;
    }
    ut_check(whole, "all six faces are filled, each 256 by 256");
    ut_check(opaque, "and every texel is opaque");
    ut_check(same, "the same request gives the same pixels, byte for byte");
    sky_data_free(&again);
    ut_check(sky_procedural_build(&other, &again), "the next variation builds");
    for (face = 0; whole && face < (uint32_t)SKY_FACE_COUNT; ++face) {
        differ = differ ||
                 memcmp(sky.face[face].pixels, again.face[face].pixels, SIDE * SIDE * 4u) != 0;
    }
    ut_check(differ, "and is a different sky");
    sky_data_free(&again);
    sky_data_free(&sky);
    ut_check(sky.face[SKY_FACE_NORTH].pixels == NULL && sky.face[SKY_FACE_DOWN].width == 0u,
             "sky_data_free takes the made faces away like any other");
}

static void check_refused(void)
{
    sky_procedural_request_t request = request_for(0u, 1u, false, 0u);
    sky_data_t               sky;

    ut_section("what does not build");
    ut_check(!sky_procedural_build(&request, &sky) && sky.face[0].pixels == NULL,
             "style 0 builds nothing and leaves the output empty");
    request.style = 9u;
    ut_check(!sky_procedural_build(&request, &sky) && sky.face[0].pixels == NULL,
             "nor does a style past the last");
    ut_check(!sky_procedural_build(NULL, &sky), "nor does no request at all");

    ut_section("variations out of range");
    request = request_for(2u, 0u, false, 0u);
    ut_check(sky_procedural_build(&request, &sky), "variation 0 is brought into range and builds");
    sky_data_free(&sky);
    request.variation = 1000u;
    ut_check(sky_procedural_build(&request, &sky), "and so is variation 1000");
    sky_data_free(&sky);
    request.variation = 0u;
    {
        /* the clamp, shown by the colour: out of range is the nearest end of the range */
        sky_procedural_request_t lowest = request_for(2u, SKY_PROCEDURAL_VARIATION_MIN, false, 0u);
        sky_procedural_request_t highest = request_for(2u, SKY_PROCEDURAL_VARIATION_MAX, false, 0u);
        float                    up[3] = { 0.3f, 0.2f, 0.6f };
        sky_procedural_request_t past = request_for(2u, 1000u, false, 0u);

        ut_check(sky_procedural_colour(&request, up) == sky_procedural_colour(&lowest, up),
                 "0 is the lowest variation");
        ut_check(sky_procedural_colour(&past, up) == sky_procedural_colour(&highest, up),
                 "and 1000 the highest");
    }
}

static void check_seams(void)
{
    uint32_t style;
    uint32_t fogged;

    ut_section("the seams");
    for (fogged = 0; fogged < 2u; ++fogged) {
        for (style = 1u; style <= 8u; ++style) {
            sky_procedural_request_t request = request_for(style, 23u, fogged != 0u, 0x6A7480u);
            uint32_t                 mismatches = 0;
            uint32_t                 short_edges = 0;
            uint32_t                 edges;

            fill_rim(&request);
            edges = check_edges(NAMES[style - 1u], &mismatches, &short_edges);
            ut_checkf(edges == 12u && short_edges == 0u,
                      "%s%s: the faces meet along twelve whole edges, with the same direction "
                      "from both sides", NAMES[style - 1u], fogged ? " in fog" : "");
            ut_checkf(mismatches == 0u,
                      "%s%s: two faces that share an edge give that edge the same colours",
                      NAMES[style - 1u], fogged ? " in fog" : "");
        }
    }
}

static void check_texels_are_directions(void)
{
    sky_procedural_request_t request = request_for(4u, 61u, false, 0u);
    sky_data_t               sky;
    bool                     close = true;
    uint32_t                 face;
    uint32_t                 i;

    ut_section("a texel is its direction's colour");
    fill_rim(&request);
    ut_check(sky_procedural_build(&request, &sky), "a starry night builds");
    for (face = 0; face < (uint32_t)SKY_FACE_COUNT; ++face) {
        for (i = 0; i < BORDER; ++i) {
            uint32_t texel = sky.face[face].pixels[rim[face][i].y * SIDE + rim[face][i].x];

            close = close && differs_by_at_most(texel, rim[face][i].colour, 4);
        }
    }
    ut_check(close, "every rim texel is the colour of its x / (side - 1) direction, give or take "
                    "the dither's four levels");
    sky_data_free(&sky);
}

static void check_fog(void)
{
    const float horizon[3] = { 0.6f, 0.8f, 0.0f };
    const float below[3] = { -0.3f, 0.2f, -0.7f };
    const float overhead[3] = { 0.1f, -0.2f, 1.0f };
    const float zero[3] = { 0.0f, 0.0f, 0.0f };
    volatile float nothing = 0.0f;
    float          broken[3] = { 0.0f, 0.0f, 1.0f };
    const uint32_t fog = 0x9A8F7Eu;
    uint32_t       style;

    broken[0] = nothing / nothing;      /* made at run time; a constant NaN draws a warning */
    ut_section("the fog at the horizon");
    for (style = 1u; style <= 8u; ++style) {
        sky_procedural_request_t request = request_for(style, 42u, true, fog);
        sky_procedural_request_t clear = request_for(style, 42u, false, 0u);

        ut_checkf(sky_procedural_colour(&request, horizon) == (0xFF000000u | fog),
                  "%s: the horizon is exactly the level's fog colour", NAMES[style - 1u]);
        ut_checkf(sky_procedural_colour(&request, below) == (0xFF000000u | fog),
                  "%s: and so is everything below it", NAMES[style - 1u]);
        ut_checkf((sky_procedural_colour(&request, zero) >> 24) == 0xFFu &&
                  (sky_procedural_colour(&clear, zero) >> 24) == 0xFFu &&
                  (sky_procedural_colour(&clear, broken) >> 24) == 0xFFu,
                  "%s: a direction of no length or with a NaN in it still gives a colour",
                  NAMES[style - 1u]);
        if (style <= 3u || style == 7u) {
            ut_checkf(sky_procedural_colour(&request, overhead) != (0xFF000000u | fog),
                      "%s: overhead the sky is its own colour, not the fog's",
                      NAMES[style - 1u]);
        }
    }
    {
        sky_procedural_request_t request = request_for(1u, 42u, true, fog);

        ut_check(sky_procedural_colour(&request, zero) == (0xFF000000u | fog),
                 "with fog, a direction of no length is the horizon, so the fog colour");
    }
}

static void check_reach(void)
{
    const float    shallow[3] = { 0.9f, 0.0f, -0.34f };     /* about 20 degrees down */
    const float    deep[3] = { 0.5f, 0.0f, -0.87f };        /* about 60 degrees down */
    const float    straight_down[3] = { 0.0f, 0.0f, -1.0f };
    const uint32_t fog = 0x9A8F7Eu;
    const uint32_t fogged = 0xFF000000u | fog;
    uint32_t       style;
    uint32_t       wrong = 0;

    ut_section("how far down the sky comes");
    for (style = 1u; style <= 8u; ++style) {
        sky_procedural_request_t all_round = request_for(style, 42u, true, fog);
        sky_procedural_request_t half_way = request_for(style, 42u, true, fog);

        all_round.reach_deg = 90u;
        half_way.reach_deg = 45u;
        wrong += (sky_procedural_colour(&all_round, straight_down) == fogged) ? 0u : 1u;
        wrong += (sky_procedural_colour(&half_way, deep) == fogged) ? 0u : 1u;
        if (style <= 3u || style == 7u) {
            wrong += (sky_procedural_colour(&all_round, shallow) != fogged) ? 0u : 1u;
            wrong += (sky_procedural_colour(&half_way, shallow) != fogged) ? 0u : 1u;
        }
    }
    ut_check(wrong == 0u,
             "at 45 degrees the sky shows 20 degrees down and is fog 60 down; at 90 it shows 20 "
             "down and only straight down is fog");
    {
        sky_procedural_request_t past = request_for(1u, 42u, true, fog);
        sky_procedural_request_t most = request_for(1u, 42u, true, fog);

        past.reach_deg = 500u;
        most.reach_deg = 90u;
        ut_check(sky_procedural_colour(&past, shallow) == sky_procedural_colour(&most, shallow),
                 "a reach past 90 is 90");
    }
    for (style = 1u; style <= 8u; ++style) {
        sky_procedural_request_t request = request_for(style, 23u, style % 2u == 0u, 0x6A7480u);
        uint32_t                 mismatches = 0;
        uint32_t                 short_edges = 0;

        request.reach_deg = (style * 11u) % 91u;
        fill_rim(&request);
        ut_checkf(check_edges(NAMES[style - 1u], &mismatches, &short_edges) == 12u &&
                      short_edges == 0u && mismatches == 0u,
                  "%s brought %u degrees down: the faces still meet without a line",
                  NAMES[style - 1u], (unsigned)request.reach_deg);
    }
}

static void report_time(void)
{
    sky_procedural_request_t request = request_for(6u, 50u, true, 0x707880u);
    sky_data_t               sky;
    clock_t                  started = clock();
    bool                     built = sky_procedural_build(&request, &sky);
    double                   seconds = (double)(clock() - started) / (double)CLOCKS_PER_SEC;

    ut_section("how long a sky takes");
    ut_check(built, "a sky with clouds edge to edge builds");
    printf("    six faces of storm clouds took %.3f s\n", seconds);
    sky_data_free(&sky);
}

int main(void)
{
    check_names();
    check_build();
    check_refused();
    check_seams();
    check_texels_are_directions();
    check_fog();
    check_reach();
    report_time();
    return ut_summary("sky procedural");
}
