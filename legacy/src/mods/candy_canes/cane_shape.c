/* cane_shape.c: see cane_shape.h. */
#include "cane_shape.h"

#include "common/model_frame.h"
#include "common/numeric.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#define TWO_PI       6.2831853f

/* A blade shorter than this is in its hilt. A lit one is 0.39 to 0.43 units. */
#define LENGTH_LEAST 0.02f

/* The hook: how wide it bends for the blade's length, and how far round it goes in radians, a
 * little more than half a circle. */
#define HOOK_BEND    0.15f
#define HOOK_TURN    3.5f

/* A stick thicker than its hook is wide would cut into itself while the blade is still short. */
#define THICK_MOST   0.55f

/* The tip is rounded off over this many radii, down to this share of the thickness. */
#define TIP_LENGTH   1.0f
#define TIP_LEFT     0.45f

/* The bands that pass a fixed point of the stick in one turn round it: one stripe and one white, so
 * the winding closes on itself. */
#define TURN_BANDS   2u

/* The line the stick is wound round. `up` runs along the blade and `side` across it. */
typedef struct path {
    float start[3];
    float up[3];
    float side[3];
    float out[3];
    float straight;
    float bend;
    float length;
    float radius;
} path_t;

static float dot(const float a[3], const float b[3])
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

/* `side` made a direction across `up`. False when it has no part that is. */
static bool square_to(const float up[3], float side[3])
{
    float along;
    int   k;

    if (!model_unit(side)) {
        return false;
    }
    along = dot(side, up);
    for (k = 0; k < 3; ++k) {
        side[k] -= up[k] * along;
    }
    return dot(side, side) > 0.01f && model_unit(side);
}

/* The strip's own width, or any direction across it when it has none. */
static bool across(const float up[3], const float width[3], float side[3])
{
    static const float ANY[2][3] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } };
    const float       *tries[3] = { width, ANY[0], ANY[1] };
    int                i;

    for (i = 0; i < 3; ++i) {
        side[0] = tries[i][0];
        side[1] = tries[i][1];
        side[2] = tries[i][2];
        if (square_to(up, side)) {
            return true;
        }
    }
    return false;
}

static bool make_path(const float corner[4][3], const cane_style_t *style, path_t *path)
{
    float width[3];
    float blade;
    int   k;

    for (k = 0; k < 3; ++k) {
        path->start[k] = (corner[0][k] + corner[1][k]) * 0.5f;
        path->up[k]    = (corner[2][k] + corner[3][k]) * 0.5f - path->start[k];
        width[k]       = corner[1][k] - corner[0][k];
    }
    blade = sqrtf(dot(path->up, path->up));
    if (!numeric_is_finite(blade) || !(blade >= LENGTH_LEAST) || !model_unit(path->up) ||
        !across(path->up, width, path->side)) {
        return false;
    }
    path->out[0] = path->up[1] * path->side[2] - path->up[2] * path->side[1];
    path->out[1] = path->up[2] * path->side[0] - path->up[0] * path->side[2];
    path->out[2] = path->up[0] * path->side[1] - path->up[1] * path->side[0];
    path->radius   = fminf(style->radius, blade * HOOK_BEND * THICK_MOST);
    path->bend     = style->hooked ? blade * HOOK_BEND : 0.0f;
    path->straight = blade - path->bend;
    path->length   = path->straight + path->bend * HOOK_TURN;
    return path->radius > 0.0f;
}

/* The point `along` the line and `around` it, with the direction it faces. */
static void place(const path_t *path, float along, float around, solid_vertex_t *v)
{
    float past = along - path->straight;
    float turned = (path->bend > 0.0f && past > 0.0f) ? past / path->bend : 0.0f;
    float c = cosf(turned);
    float s = sinf(turned);
    float tip = path->radius * TIP_LENGTH;
    float share = numeric_clamp((path->length - along) / tip, 0.0f, 1.0f);
    float radius = path->radius * (TIP_LEFT + (1.0f - TIP_LEFT) * sqrtf(share * (2.0f - share)));
    int   k;

    for (k = 0; k < 3; ++k) {
        /* Outwards from the middle of the hook's bend. On the straight part it is the side the
         * hook does not lean to. */
        float outwards = path->up[k] * s - path->side[k] * c;
        float middle = path->start[k];

        if (turned > 0.0f) {
            middle += path->up[k] * path->straight + path->side[k] * path->bend +
                      outwards * path->bend;
        } else {
            middle += path->up[k] * along;
        }
        v->normal[k]   = outwards * cosf(around) + path->out[k] * sinf(around);
        v->position[k] = middle + v->normal[k] * radius;
    }
}

/* The small round face the stick ends in. */
static uint32_t close_tip(const path_t *path, solid_vertex_t *out)
{
    const float    step = TWO_PI / (float)CANE_SIDES;
    solid_vertex_t middle;
    solid_vertex_t opposite;
    float          forward[3];
    float          turned = (path->bend > 0.0f) ? HOOK_TURN : 0.0f;
    uint32_t       count = 0;
    uint32_t       side;
    int            k;

    place(path, path->length, 0.0f, &middle);
    place(path, path->length, TWO_PI * 0.5f, &opposite);
    for (k = 0; k < 3; ++k) {
        middle.position[k] = (middle.position[k] + opposite.position[k]) * 0.5f;
        forward[k]         = path->up[k] * cosf(turned) + path->side[k] * sinf(turned);
    }
    for (side = 0; side < CANE_SIDES; ++side) {
        solid_vertex_t *v = &out[count];
        int             i;

        v[0] = middle;
        place(path, path->length, step * (float)side, &v[1]);
        place(path, path->length, step * (float)(side + 1u), &v[2]);
        for (i = 0; i < 3; ++i) {
            v[i].normal[0] = forward[0];
            v[i].normal[1] = forward[1];
            v[i].normal[2] = forward[2];
            v[i].paint     = CANE_PAINT_WHITE;
        }
        count += 3u;
    }
    return count;
}

/* The piece of the stick in `row` at `side`, whose edges lean with the winding. Answers 6, or 0
 * when it lies wholly past an end of the stick, where every height has been brought back to it. */
static uint32_t piece(const path_t *path, float band, uint32_t row, uint32_t side,
                      solid_vertex_t *out)
{
    solid_vertex_t quad[4];
    float          along[4];
    uint32_t       i;

    for (i = 0; i < 4u; ++i) {
        uint32_t edge = side + (i & 1u);
        float    lean = (float)TURN_BANDS * (float)edge / (float)CANE_SIDES;
        float    at = (float)(row + (i >> 1)) / (float)CANE_STEPS;

        along[i] = numeric_clamp((at + lean - (float)TURN_BANDS) * band, 0.0f, path->length);
        place(path, along[i], TWO_PI * (float)edge / (float)CANE_SIDES, &quad[i]);
        quad[i].paint = ((row / CANE_STEPS) % 2u == 0u) ? CANE_PAINT_STRIPE : CANE_PAINT_WHITE;
    }
    if (along[0] == along[2] && along[1] == along[3]) {
        return 0u;
    }
    out[0] = quad[0];
    out[1] = quad[1];
    out[2] = quad[3];
    out[3] = quad[0];
    out[4] = quad[3];
    out[5] = quad[2];
    return 6u;
}

uint32_t cane_shape_build(const float corner[4][3], const cane_style_t *style,
                          solid_vertex_t *out)
{
    path_t   path;
    uint32_t stripes = style->stripes;
    uint32_t count = 0;
    uint32_t rows;
    uint32_t row;
    uint32_t side;
    float    band;

    if (!make_path(corner, style, &path)) {
        return 0u;
    }
    stripes = (stripes < CANE_STRIPES_LEAST) ? CANE_STRIPES_LEAST : stripes;
    stripes = (stripes > CANE_STRIPES_MOST) ? CANE_STRIPES_MOST : stripes;
    band    = path.length / (float)(stripes * 2u);
    rows    = (stripes * 2u + TURN_BANDS) * CANE_STEPS;
    for (row = 0; row < rows; ++row) {
        for (side = 0; side < CANE_SIDES; ++side) {
            count += piece(&path, band, row, side, &out[count]);
        }
    }
    return count + close_tip(&path, &out[count]);
}
