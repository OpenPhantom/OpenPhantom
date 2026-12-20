/* present_wrap.c: see present_wrap.h.
 *
 * Over all eleven levels the models below are worn by things to pick up, except that three things
 * that only stand there wear the small health's. The guns a character holds are other models.
 */
#include "present_wrap.h"

#include <string.h>

/* The paper, then the ribbon. */
static const float WHITE_RED[PRESENT_PAINTS][3] = {
    { 244.0f, 244.0f, 248.0f }, { 214.0f, 26.0f, 34.0f }
};
static const float RED_WHITE[PRESENT_PAINTS][3] = {
    { 206.0f, 24.0f, 34.0f }, { 246.0f, 246.0f, 250.0f }
};
static const float GREEN_GOLD[PRESENT_PAINTS][3] = {
    { 20.0f, 128.0f, 56.0f }, { 244.0f, 196.0f, 62.0f }
};
static const float BLUE_SILVER[PRESENT_PAINTS][3] = {
    { 38.0f, 92.0f, 206.0f }, { 224.0f, 232.0f, 244.0f }
};

typedef struct wrapped_model {
    const char *model;
    const char *mesh;                      /* the one the box goes round */
    const float (*paint)[3];
} wrapped_model_t;

static const wrapped_model_t MODELS[] = {
    { "pwrbacta.3do", "bottle", WHITE_RED },      /* a little health */
    { "pwraid1.3do",  "pistol", RED_WHITE },      /* all of it */
    { "pwrshld1.3do", "pistol", BLUE_SILVER },    /* the shield */
    { "pwrblst1.3do", "pistol", GREEN_GOLD },     /* the blaster */
    { "pwrrckt.3do",  "pistol", GREEN_GOLD },     /* the gatling */
    { "pwrbaz1.3do",  "pistol", GREEN_GOLD },     /* the rocket launcher */
    { "pwrbiggn.3do", "pistol", GREEN_GOLD }      /* Captain Panaka's gun */
};

/* A name in a record of `size` characters, which may fill it without a zero at its end. */
static int same(const char *name, size_t size, const char *wanted)
{
    size_t length = strlen(wanted);

    return length < size && memcmp(name, wanted, length + 1u) == 0;
}

present_part_t present_wrap_find(const char *model, size_t model_size, const char *mesh,
                                 size_t mesh_size, const float (**paint)[3])
{
    size_t i;

    for (i = 0; i < sizeof MODELS / sizeof MODELS[0]; ++i) {
        if (same(model, model_size, MODELS[i].model)) {
            *paint = MODELS[i].paint;
            return same(mesh, mesh_size, MODELS[i].mesh) ? PRESENT_WRAPPED : PRESENT_HIDDEN;
        }
    }
    return PRESENT_NONE;
}
