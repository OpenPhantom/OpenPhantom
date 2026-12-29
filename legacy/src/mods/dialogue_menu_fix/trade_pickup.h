/* trade_pickup.h: a pickup handed over by a conversation can be collected. */
#ifndef DIALOGUE_MENU_FIX_TRADE_PICKUP_H
#define DIALOGUE_MENU_FIX_TRADE_PICKUP_H

/* Reads its own key, [dialogue_menu_fix] TradePickup, and stays off with a line in the log when
 * the engine's script spawn cannot be found. */
void trade_pickup_install(void);

#endif
