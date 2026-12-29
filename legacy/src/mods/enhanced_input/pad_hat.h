/* pad_hat.h: the hat of the pad under Wine, which answered "up" for ever.
 *
 * On a Steam Deck the player walked forward with nothing touched. The game asks WinMM for the
 * pad with joyGetPosEx and a word of flags that says which fields it wants. For the hat it sets
 * JOY_RETURNPOVCTS, the angle in hundredths of a degree, and leaves out JOY_RETURNPOV. Windows
 * fills the angle in for either flag. Wine fills it in for JOY_RETURNPOV alone, reports success
 * all the same, and leaves the field as the caller had it. The caller had cleared it, and zero is
 * a true angle: straight up. The shipped bindings walk the player forward on that.
 *
 * What this does. Adds JOY_RETURNPOV to the word, in the instruction that sets it and in the cell
 * it was set in, so Wine writes the hat like every other field. The hat then works there too,
 * which a neutral answer in its place would not have given.
 *
 * Under Wine only. Windows needs nothing here and keeps the word it was always asked with.
 *
 * Reported with its cause in issue 59.
 */
#ifndef ENHANCED_INPUT_PAD_HAT_H
#define ENHANCED_INPUT_PAD_HAT_H

#include <stdbool.h>
#include <stdint.h>

/* The word the game should ask with, given the one it does. A word that does not ask for the hat
 * is answered unchanged. */
uint32_t pad_hat_flags(uint32_t flags);

/* Repairs a site already found: the immediate, then the cell its operand names. False when the
 * site does not hold what it should or cannot be written. Safe to repeat. */
bool pad_hat_repair_at(uintptr_t site);

/* Finds the site and repairs it under Wine, and does nothing on Windows. Without it the rest of
 * the pad works as before. */
bool pad_hat_install(void);

#endif /* ENHANCED_INPUT_PAD_HAT_H */
