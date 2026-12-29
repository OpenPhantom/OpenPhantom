/* world_pass.h: the seam this module draws in, and the one write it makes into the engine.
 *
 * The world submit opens a scene, clears the picture when it was the one that opened it, returns
 * early when there is no world, and then applies the world's own render state as the last thing
 * before its first face is submitted. That last call is the seam: it is reached on every world
 * submit, only on a frame that draws a world, and only from the world's own pass.
 *
 * The clear is the wrong site, for two reasons, each measured.
 * It runs only when the world submit was what opened the scene, and five routines can open one,
 * text drawing among them, so anything drawn earlier in a frame took the sky away with nothing in
 * the log to say so. It runs before the "no world" return, so it fired in frames with no level.
 *
 * The redirect stays for the whole session, because the developer panel's Sky row can ask for a
 * sky in the middle of a level. With no sky to draw the hook only calls the engine. No other
 * module redirects this call.
 *
 * One change in behaviour: on a frame where the engine skipped its own clear the sky is drawn
 * anyway, where the unmodified game leaves the previous picture standing.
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
