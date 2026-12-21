/* rumble_rule.c: see rumble_rule.h. */
#include "rumble_rule.h"

#include "common/numeric.h"

#include <stddef.h>

/* A scratch is a tap and forty points of health at once is all the pad has. */
#define HIT_LEAST          0.35f
#define HIT_FULL_AT        40.0f
#define HIT_LEAST_MS       140u
#define HIT_MS_A_POINT     8u
#define HIT_MOST_MS        460u
#define HIT_LIGHT_SHARE    0.7f

#define DEATH_MS           600u

/* The engine gives the weakest push a fifth of the strongest one's size, and so does this. */
#define PUSH_LEAST         0.2f
#define PUSH_MS            260u
#define PUSH_HEAVY_SHARE   0.6f

/* A new pulse never cuts a stronger one that is still running short. */
static void pulse(rumble_state_t *state, float heavy, float light, uint32_t ms)
{
    if (state->left_ms == 0u) {
        state->heavy = 0.0f;
        state->light = 0.0f;
    }
    state->heavy   = numeric_clamp(heavy > state->heavy ? heavy : state->heavy, 0.0f, 1.0f);
    state->light   = numeric_clamp(light > state->light ? light : state->light, 0.0f, 1.0f);
    state->left_ms = ms > state->left_ms ? ms : state->left_ms;
}

static void hit(rumble_state_t *state, int32_t points, bool dead)
{
    float    level = HIT_LEAST + (1.0f - HIT_LEAST) * ((float)points / HIT_FULL_AT);
    uint32_t ms = HIT_LEAST_MS + (uint32_t)points * HIT_MS_A_POINT;

    if (dead) {
        pulse(state, 1.0f, 1.0f, DEATH_MS);
        return;
    }
    pulse(state, level, level * HIT_LIGHT_SHARE, ms > HIT_MOST_MS ? HIT_MOST_MS : ms);
}

static void watch_health(rumble_state_t *state, const rumble_sample_t *sample, uint32_t elapsed_ms)
{
    if (!state->primed || sample->health >= state->health) {
        state->primed     = true;
        state->health     = sample->health;
        state->waiting_ms = 0u;
        return;
    }
    if (sample->health_flash >= RUMBLE_FLASH_PEAK) {
        hit(state, state->health - sample->health, sample->health <= 0);
    } else if (state->waiting_ms + elapsed_ms < RUMBLE_FLASH_WAIT_MS) {
        state->waiting_ms += elapsed_ms;
        return;                      /* the same drop is asked about again */
    }
    state->health     = sample->health;
    state->waiting_ms = 0u;
}

void rumble_rule_step(rumble_state_t *state, const rumble_sample_t *sample, uint32_t elapsed_ms,
                      float *heavy, float *light)
{
    state->left_ms = (state->left_ms > elapsed_ms) ? state->left_ms - elapsed_ms : 0u;
    if (!sample->known) {
        state->primed     = false;
        state->pushing    = false;
        state->waiting_ms = 0u;
    } else {
        watch_health(state, sample, elapsed_ms);
        if (sample->pushing && !state->pushing) {
            float level = PUSH_LEAST +
                          (1.0f - PUSH_LEAST) * numeric_clamp(sample->push_charge, 0.0f, 1.0f);

            pulse(state, level * PUSH_HEAVY_SHARE, level, PUSH_MS);
        }
        state->pushing = sample->pushing;
    }
    *heavy = (state->left_ms > 0u) ? state->heavy : 0.0f;
    *light = (state->left_ms > 0u) ? state->light : 0.0f;
}

uint16_t rumble_rule_motor(float level, float strength)
{
    return (uint16_t)(numeric_clamp(level, 0.0f, 1.0f) * numeric_clamp(strength, 0.0f, 1.0f) *
                      65535.0f);
}
