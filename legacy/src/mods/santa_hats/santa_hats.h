/* santa_hats.h: a Santa hat on every character's head.
 *
 * A white brim, a red tube that folds over and hangs out behind the head, and a white bobble at
 * its end, built in code from the head mesh of each model that has a node named "head" and drawn
 * on it every frame, so it follows animation and cutscenes. NPCs, the player, droids that are
 * characters and the animals all wear one; turrets, statues and vehicles do not (the skip list in
 * hat_shape.c).
 *
 * One switch, [santa_hats] Hats, off unless the settings file says 1, and four numbers that tune
 * the hat's shape (hat_spine.h), all read again about once a second so the developer menu's rows
 * take effect while the game runs. The hats are this machine's own picture: in a multiplayer
 * session each player turns them on for themselves, and nothing of them reaches the others. With
 * the switch off the one hook this DLL places
 * forwards to the engine and does nothing else.
 *
 *   hat_shape.c  where the hat sits, measured from the head's vertices
 *   hat_spine.c  the curve the tube follows, and the four numbers that shape it
 *   hat_mesh.c   the hat itself: the brim, the folded tube and the bobble
 *   hat_frame.c  the hat's two colours
 *   hat_cache.c  one hat per model, measured the first time the model is drawn
 *   hat_draw.c   the detour on fx_thingDraw and the draw
 * The camera, the engine's records and the arithmetic each frame are common/model_view.h's,
 * common/model_records.h's and common/model_frame.h's.
 */
#ifndef SANTA_HATS_SANTA_HATS_H
#define SANTA_HATS_SANTA_HATS_H

#include <stdbool.h>

#define SANTA_HATS_SECTION "santa_hats"

void santa_hats_install(void);

/* Hats are drawn now: switched on and installed. */
bool santa_hats_live(void);

/* Reads the switch and the shape again when a second has passed since the last read.
 * Cheap to call per drawn character. */
void santa_hats_poll(void);

#endif /* SANTA_HATS_SANTA_HATS_H */
