/* world_pass.h: the seam this module draws in, and the one write it makes into the engine.
 *
 * The world submit opens a scene, clears the picture when it was the one that opened it, returns
 * early when there is no world, and then applies the world's own render state as the last thing
 * before its first face is submitted. That last call is the seam: it is reached on every world
 * submit, only on a frame that draws a world, and only from the world's own pass.
 *
 * The clear was tried first and is the wrong site, for three reasons, each measured.
 * It runs only when the world submit was what opened the scene, and five routines can open one,
 * text drawing among them, so anything drawn earlier in a frame took the sky away with nothing in
 * the log to say so. It runs before the "no world" return, so it fired in frames with no level.
 * And it reads as "the clear is also the sky", which the next reader has to un-learn.
 *
 * The redirect stays for the whole session. It used to be written only while a level carried a
 * sky and taken out again after, but the developer panel's Sky row can ask for one in the middle
 * of a level, and something has to be running every frame to notice. So the hook runs every frame
 * and, with no sky to draw, calls the engine and does nothing else. No other module redirects this
 * call.
 *
 * One consequence, and it is a change, not a repair: on a frame where the engine skipped its own
 * clear, the sky is drawn anyway, where the unmodified game would leave the previous picture
 * standing. A sky covers every direction, so this is the better answer. It is not what the engine
 * did.
 *
 * Internal to editor_b3d_compatibility.
 */
#ifndef EDITOR_B3D_COMPATIBILITY_WORLD_PASS_H
#define EDITOR_B3D_COMPATIBILITY_WORLD_PASS_H

#include <stdbool.h>
#include <stdint.h>

/* Called inside the seam, once a frame, with the sky's own drawing to do. */
typedef void (*world_pass_fn_t)(void);

/* Resolves the seam and redirects it, once. `draw` is called inside it every frame a world is
 * drawn. False when the site does not resolve, with the reason in the log; nothing is written
 * then. */
bool world_pass_install(world_pass_fn_t draw);

#endif /* EDITOR_B3D_COMPATIBILITY_WORLD_PASS_H */
