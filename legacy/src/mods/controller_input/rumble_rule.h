/* rumble_rule.h: when the controller rumbles and how hard, with no engine and no pad in it.
 *
 * Two things are felt: damage the player takes, harder and longer the more it was, and a Force
 * push, harder the fuller the meter was. Health is also changed by a level start and a savegame,
 * and neither is a hit. The engine flashes the health bar for a hit and not for a load, so a drop
 * counts only once the flash is seen with it.
 */
#ifndef CONTROLLER_INPUT_RUMBLE_RULE_H
#define CONTROLLER_INPUT_RUMBLE_RULE_H

#include <stdbool.h>
#include <stdint.h>

/* The health bar's flash target after a hit, and how long a drop waits for it. The engine writes
 * the health first and the flash a few instructions later, so a sample can fall between them. */
#define RUMBLE_FLASH_PEAK     3.0f
#define RUMBLE_FLASH_WAIT_MS  50u

typedef struct rumble_sample {
    bool    known;          /* a player and their status were there to read */
    int32_t health;         /* 0 to 100 */
    float   health_flash;
    bool    pushing;        /* a Force push is running */
    float   push_charge;    /* 0 to 1 */
} rumble_sample_t;

typedef struct rumble_state {
    bool     primed;        /* `health` holds a value to compare with */
    int32_t  health;
    uint32_t waiting_ms;    /* how long a drop has waited for the flash */
    bool     pushing;
    float    heavy;         /* the low motor, 0 to 1, while heavy_ms is left */
    float    light;         /* the high motor */
    uint32_t left_ms;
} rumble_state_t;

/* One sample, `elapsed_ms` after the one before it. Answers what the two motors are to do now, each
 * from 0 to 1, before the player's own strength setting. */
void rumble_rule_step(rumble_state_t *state, const rumble_sample_t *sample, uint32_t elapsed_ms,
                      float *heavy, float *light);

/* A motor level as XInput takes it: `level` times `strength`, both held to 0 to 1. */
uint16_t rumble_rule_motor(float level, float strength);

#endif /* CONTROLLER_INPUT_RUMBLE_RULE_H */
