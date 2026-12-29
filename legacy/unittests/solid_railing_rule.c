/* solid_railing_rule.c: which face is the railing that looks the wrong way, and that it is put
 * back as it was.
 *
 * The neighbour is the railing's next metre in the same level, as the level stores it.
 */
#include "unittest.h"

#include "solid_railing_rule.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static const float NEIGHBOUR_CORNER[4][3] = {
    { 135.0f, 130.046875f, 37.453125f },
    { 134.0f, 130.046875f, 37.453125f },
    { 134.0f, 130.109375f, 37.0f },
    { 135.0f, 130.109375f, 37.0f }
};
static const float NEIGHBOUR_NORMAL[3] = { 0.0f, 0.99061f, 0.13664f };

static uint8_t  face_byte;
static uint8_t  seen_byte;
static uint32_t asked;
static void    *answer;

static void *__cdecl fake_probe(const float *from, const float *to, float lift, float radius,
                                uint32_t mask)
{
    (void)from;
    (void)to;
    (void)lift;
    (void)radius;
    (void)mask;
    seen_byte = face_byte;
    ++asked;
    return answer;
}

static void the_face(void)
{
    float corners[4][3];
    float normal[3];

    ut_section("the face");
    ut_check(railing_is_face(RAILING_CORNER, RAILING_NORMAL, 4u, 0x00u),
             "the railing as the level ships it");
    ut_check(railing_is_face(RAILING_CORNER, RAILING_NORMAL, 4u, 0x60u),
             "the two bits the drawing keeps in the same byte do not hide it");
    ut_check(!railing_is_face(RAILING_CORNER, RAILING_NORMAL, 4u, 0x80u),
             "a face already turned is left alone");
    ut_check(!railing_is_face(RAILING_CORNER, RAILING_NORMAL, 3u, 0x00u), "a triangle is not it");
    ut_check(!railing_is_face(NEIGHBOUR_CORNER, NEIGHBOUR_NORMAL, 4u, 0x00u),
             "the next metre of railing is not it");

    memcpy(normal, NEIGHBOUR_NORMAL, sizeof normal);
    ut_check(!railing_is_face(RAILING_CORNER, normal, 4u, 0x00u),
             "a level where the face has been repaired is left alone");
    memcpy(corners, RAILING_CORNER, sizeof corners);
    corners[2][2] += 0.01f;
    ut_check(!railing_is_face((const float (*)[3])corners, RAILING_NORMAL, 4u, 0x00u),
             "a corner a centimetre away is another face");
}

static void the_steps(void)
{
    const float nan_value = NAN;

    ut_section("the steps worth asking about");
    ut_check(railing_near(135.4f, 130.2f, 3u), "a droid at the railing");
    ut_check(railing_near(135.4f, 130.2f, 0u), "a probe that takes any face");
    ut_check(!railing_near(135.4f, 130.2f, 0x100u), "a probe for something other than walls");
    ut_check(railing_near(134.8f, 130.2f, 3u), "a body in the next cell that reaches it");
    ut_check(!railing_near(133.9f, 130.2f, 3u), "too far along the platform");
    ut_check(!railing_near(135.4f, 132.1f, 3u), "too far across it");
    ut_check(!railing_near(nan_value, 130.2f, 3u), "a position that is not a number");
}

static void the_second_question(void)
{
    const float from[3] = { 135.5f, 130.25f, 37.0f };
    const float to[3] = { 135.5f, 130.2f, 37.0f };
    int         wall = 0;

    ut_section("the second question");
    face_byte = 0x20u;
    answer = &wall;
    ut_check(railing_ask_turned(fake_probe, &face_byte, from, to, 0.4f, 0.139f, 3u) == &wall,
             "the probe's answer is handed on");
    ut_check(asked == 1u && seen_byte == 0xA0u, "it is asked once, with the face turned");
    ut_check(face_byte == 0x20u, "the face is put back as it was");
    answer = NULL;
    ut_check(railing_ask_turned(fake_probe, &face_byte, from, to, 0.4f, 0.139f, 3u) == NULL,
             "no answer stays no answer");
    ut_check(face_byte == 0x20u, "and the face is put back then too");
}

int main(void)
{
    the_face();
    the_steps();
    the_second_question();
    return ut_summary("solid railing rule");
}
