/* trade_pickup_rule.h: which script a pickup handed over by a conversation runs.
 *
 * Kept apart from the hook so the unit test can ask it without a game.
 */
#ifndef DIALOGUE_MENU_FIX_TRADE_PICKUP_RULE_H
#define DIALOGUE_MENU_FIX_TRADE_PICKUP_RULE_H

#include <stdint.h>

/* The classes the player's contact handler hands to its pickup routine: shield, health and every
 * weapon. Quest items are class 0 and are collected by their own script. */
#define TRADE_PICKUP_CLASS_FIRST  0x0A
#define TRADE_PICKUP_CLASS_LAST   0x1B

/* "Take the placement's own script." The spawner tests for exactly this value. */
#define TRADE_PICKUP_OWN_SCRIPT   (-1)

/* The script the spawner is to be given: the one that was asked for, except that a pickup which
 * has a script of its own keeps it. */
static inline int32_t trade_pickup_script(int32_t class_id, int32_t own_script,
                                          int32_t asked_script)
{
    if (class_id < TRADE_PICKUP_CLASS_FIRST || class_id > TRADE_PICKUP_CLASS_LAST) {
        return asked_script;
    }
    if (own_script < 0 || own_script == asked_script) {
        return asked_script;
    }
    return TRADE_PICKUP_OWN_SCRIPT;
}

#endif
