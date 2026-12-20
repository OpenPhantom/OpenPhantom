/* print_pool.h: the engine's ground print pool, and the slots in it the engine forgets.
 *
 * Footprints in sand, mud and snow, and the wet prints after water, are all drawn through one
 * pool that fxprint_tick (0x0043A44E) walks once a frame. A slot holding a static print is
 * projected onto the ground once and never visited again, and the tick frees a slot only on a
 * pass that projects it and only when its short life is already over by then. A static print
 * whose first projection came within that life is therefore never freed, and after about 256
 * prints in a level no print of any kind appears until the next level empties the pool.
 *
 * This finds the pool and frees exactly those slots, with the store the tick itself makes when
 * it frees one. Freeing a slot twice is freeing it once, so two DLLs sweeping the same pool in
 * one frame do no harm.
 */
#ifndef COMMON_PRINT_POOL_H
#define COMMON_PRINT_POOL_H

#include <stdbool.h>
#include <stdint.h>

/* --- The pool, as fxprint_tick walks it -------------------------------------------------------
 * 0x100 slots (the `cmp [ebp-8],0x100` at 0x0043A476) of 0x48 bytes (`add ecx,0x48` at
 * 0x0043A470). Per slot:
 *   +0x00 u32  in use; the tick skips a slot holding 0 (0x0043A486) and frees one by storing 0
 *              (0x0043A5EB)
 *   +0x04 u32  dynamic; a static print is projected once and never visited again (0x0043A4C6)
 *   +0x3C f32  the game time it was last projected, 0 before the first (0x0043A4B3, 0x0043A5C2)
 * A static slot is freed only on the pass that projects it, and only when its life has run out by
 * then (0x0043A5C8). A sweep of the image for the pool's address finds it at the allocation
 * (0x0043A339, 0x0043A35C), the tick (0x0043A45E) and fxprint_reset (0x0043AB92), which empties
 * the whole pool when a level starts. */
#define PRINT_POOL_SLOTS      0x100u
#define PRINT_POOL_STRIDE     0x48u
#define PRINT_POOL_IN_USE     0x00u
#define PRINT_POOL_DYNAMIC    0x04u
#define PRINT_POOL_LAST_DRAW  0x3Cu

/* Whether a slot is one the engine will never free: in use, static, and projected already. */
bool print_pool_slot_forgotten(uint32_t in_use, uint32_t dynamic, float last_draw);

/* Frees every forgotten slot of `slots` slots of `stride` bytes at `pool` by clearing its in use
 * word. Answers how many it freed. */
uint32_t print_pool_sweep(uint8_t *pool, uint32_t slots, uint32_t stride);

/* The pool in the running image, found by fxprint_tick's walk and held to lie wholly inside the
 * image, or NULL. Install time only: it reads through the asking form. */
uint8_t *print_pool_resolve(void);

#endif /* COMMON_PRINT_POOL_H */
