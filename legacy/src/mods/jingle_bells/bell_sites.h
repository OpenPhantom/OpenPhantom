/* bell_sites.h: where the engine starts a swing and takes a pickup.
 *
 * Nothing here writes. The patterns are resolved once at install.
 */
#ifndef JINGLE_BELLS_BELL_SITES_H
#define JINGLE_BELLS_BELL_SITES_H

#include <stdbool.h>
#include <stdint.h>

/* Plr_StartSwing(row): starts the swing in that row of the swing table for the player's record.
 * multiplayer.dll calls it for a far player too, with that player in the record. */
typedef void (__cdecl *start_swing_fn_t)(int32_t row);
#define START_SWING_PROLOGUE 8u
#define PLAYER_OBJECT        0x0Cu     /* the object in the record, read at 0x0044E87C */
#define OBJECT_POSITION      0x18u     /* float[3] */

/* Plr_PickUp(kind, object): the player touches a pickup. The flag goes up on the object when it is
 * taken, 0x0044898F. */
typedef void (__cdecl *pick_up_fn_t)(uint32_t kind, void *object);
#define PICK_UP_PROLOGUE     6u
#define OBJECT_TAKEN         8u

typedef struct bell_sites {
    uintptr_t                start_swing;     /* 0x0044E858 */
    uintptr_t                pick_up;         /* 0x00448894 */
    const volatile uint32_t *player;          /* the player's record, a pointer, 0x004B5220 */
} bell_sites_t;

/* Resolves the table and fills `out`. False, with the reason logged, when any location did not
 * resolve; nothing may then be installed. */
bool bell_sites_resolve(bell_sites_t *out);

#endif /* JINGLE_BELLS_BELL_SITES_H */
