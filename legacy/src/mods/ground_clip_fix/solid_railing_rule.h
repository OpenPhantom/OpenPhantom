/* solid_railing_rule.h: which face of a level is the railing that looks the wrong way.
 *
 * Kept apart from the hook so the unit test can ask it without a game.
 */
#ifndef GROUND_CLIP_FIX_SOLID_RAILING_RULE_H
#define GROUND_CLIP_FIX_SOLID_RAILING_RULE_H

#include <stdbool.h>
#include <stdint.h>

/* The Federation ship's fighter bay, the platform beside the ramp. The cell the face lies in, and
 * the face as the level stores it: four corners in order and the way it looks. */
#define RAILING_CELL_X   135
#define RAILING_CELL_Y   130
#define RAILING_CORNERS  4u

static const float RAILING_CORNER[RAILING_CORNERS][3] = {
    { 135.0f, 130.046875f, 37.453125f },
    { 136.0f, 130.046875f, 37.453125f },
    { 136.0f, 130.109375f, 37.0f },
    { 135.0f, 130.109375f, 37.0f }
};
static const float RAILING_NORMAL[3] = { 0.0f, -0.99061f, -0.13664f };

/* The bit that makes a face a wall, in the word the wall probe is given a mask for. */
#define RAILING_WALL_GROUP  0x0001u

/* The engine's own mark for a face whose collision looks the other way from its picture. */
#define RAILING_TURNED      0x80u

#define RAILING_TOLERANCE   0.002f

/* How far past the cell a step is still worth asking about. The probe gathers the cells its ball
 * reaches from the end of the step, and no walking body is as wide as this. */
#define RAILING_REACH       1.0f

static inline bool railing_same(float a, float b)
{
    const float apart = a - b;

    return apart > -RAILING_TOLERANCE && apart < RAILING_TOLERANCE;
}

/* A step that could meet the railing. A position that is not a number fails every comparison. */
static inline bool railing_near(float x, float y, uint32_t mask)
{
    return (mask == 0u || (mask & RAILING_WALL_GROUP) != 0u) &&
           x > (float)RAILING_CELL_X - RAILING_REACH &&
           x < (float)(RAILING_CELL_X + 1) + RAILING_REACH &&
           y > (float)RAILING_CELL_Y - RAILING_REACH &&
           y < (float)(RAILING_CELL_Y + 1) + RAILING_REACH;
}

/* The face itself, by everything that places it. Another level has something else in that cell,
 * and a level somebody has repaired has the face looking the right way or already turned. */
static inline bool railing_is_face(const float corners[RAILING_CORNERS][3], const float normal[3],
                                   uint32_t corner_count, uint32_t turn_byte)
{
    uint32_t i;
    uint32_t axis;

    if (corner_count != RAILING_CORNERS || (turn_byte & RAILING_TURNED) != 0u) {
        return false;
    }
    for (axis = 0; axis < 3u; ++axis) {
        if (!railing_same(normal[axis], RAILING_NORMAL[axis])) {
            return false;
        }
        for (i = 0; i < RAILING_CORNERS; ++i) {
            if (!railing_same(corners[i][axis], RAILING_CORNER[i][axis])) {
                return false;
            }
        }
    }
    return true;
}

typedef void *(__cdecl *railing_probe_t)(const float *from, const float *to, float lift,
                                         float radius, uint32_t mask);

/* The same question once more with the face turned, and the face put back as it was. Everything
 * else in reach has already answered no, so an answer here is the railing's. */
static inline void *railing_ask_turned(railing_probe_t probe, volatile uint8_t *turn_byte,
                                       const float *from, const float *to, float lift,
                                       float radius, uint32_t mask)
{
    const uint8_t before = *turn_byte;
    void         *hit;

    *turn_byte = (uint8_t)(before | RAILING_TURNED);
    hit = probe(from, to, lift, radius, mask);
    *turn_byte = before;
    return hit;
}

#endif /* GROUND_CLIP_FIX_SOLID_RAILING_RULE_H */
