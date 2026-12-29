/* original_hold_rule.h: what the hold for the original movement decides, without the game.
 *
 * The game names a key by its DirectInput number and a pad button by 0x100 plus its place in the
 * joystick report. The settings name them the way Windows and XInput do, so both are translated
 * here, once, for the reader that has to keep them from the game.
 */
#ifndef ENHANCED_INPUT_ORIGINAL_HOLD_RULE_H
#define ENHANCED_INPUT_ORIGINAL_HOLD_RULE_H

#include <stdbool.h>
#include <stdint.h>

/* No control of the game's: nothing to keep from it. */
#define ORIGINAL_HOLD_NO_CONTROL (-1)

typedef struct original_hold_rule {
    int32_t  key;             /* Windows virtual key code, 0 for none */
    uint32_t buttons;         /* XInput button bits, 0 for none; two bits make a chord */
    int32_t  key_control;     /* what the game calls that key */
    int32_t  button_control;  /* and that button; none for a chord, whose halves stay the game's */
} original_hold_rule_t;

/* Fills the rule from the two settings. A key code outside 1 to 255 is no key. */
void original_hold_rule_set(original_hold_rule_t *rule, int32_t key, uint32_t buttons);

/* Whether the hold is down. `live` is the scheme being on and the game taking movement input. */
bool original_hold_rule_down(const original_hold_rule_t *rule, bool live, bool key_down,
                             uint32_t buttons_down);

/* Whether the game must not see this control. `pad_seen` is XInput answering for the pad: without
 * it the button cannot hold anything, so a joystick the game alone can read keeps all of its
 * buttons. */
bool original_hold_rule_keeps(const original_hold_rule_t *rule, bool live, bool pad_seen,
                              uint32_t control);

#endif /* ENHANCED_INPUT_ORIGINAL_HOLD_RULE_H */
