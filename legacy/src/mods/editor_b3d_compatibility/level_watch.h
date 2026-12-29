/* level_watch.h: which level file the engine just opened.
 *
 * The campaign's level load hands a path to the world loader, and that one call is the only place
 * in the image where the final path and the resulting world are both in hand. Final matters: the
 * developer panel's start-level row substitutes the path of its own chosen level upstream of this
 * point, so a reader placed any earlier sees the path the campaign asked for and not the one that
 * was opened. The world pointer matters because a load can fail, and a level that failed to load
 * has no data worth reading.
 *
 * The call is redirected; the loader itself is left alone. The loader has exactly one caller, so a
 * redirect reaches every load there is, and a redirect can be taken back again. A detour cannot.
 *
 * Internal to editor_b3d_compatibility.
 */
#ifndef EDITOR_B3D_COMPATIBILITY_LEVEL_WATCH_H
#define EDITOR_B3D_COMPATIBILITY_LEVEL_WATCH_H

#include <stdbool.h>

/* Called once per level load, with the path the engine opened and whether a world came back. The
 * callback runs while the load is on the stack, at human rates, with no frame being drawn. */
typedef void (*level_watch_fn_t)(const char *path, bool loaded);

/* Resolves the call and redirects it. False when the site does not resolve, with the reason in
 * the log; nothing is written into the engine then. */
bool level_watch_install(level_watch_fn_t on_level);

#endif /* EDITOR_B3D_COMPATIBILITY_LEVEL_WATCH_H */
