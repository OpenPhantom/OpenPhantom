/* level_watch.c: see level_watch.h. */
#include "level_watch.h"

#include "common/logging.h"
#include "common/memory.h"
#include "common/patch.h"
#include "common/signature.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* --- 0x0043F847, the world loader's one call ------------------------------------------------- *
 *
 *   0043F840  83 C4 08                the previous call's two arguments cleaned
 *   0043F843  8D 55 80                lea edx,[ebp-0x80]     the path built in a local
 *   0043F846  52                      push edx
 *   0043F847  E8 <rel32>              call the world loader  <- the call this redirects
 *   0043F84C  83 C4 04                its one argument cleaned: cdecl
 *   0043F84F  A3 <cell>               mov [the level],eax    the world it answered
 *
 * The displacement is masked, so the pattern still matches once the redirect has been written
 * and resolving a second time cannot go wrong; the bytes after it are not, since they are what
 * make the site unique. The loader itself is left untouched, so the redirect can be taken back
 * again later. */
static const uint8_t SIG_LEVEL_LOAD[] = {
    0x8D, 0x55, 0x80,                                /* lea edx,[ebp-0x80]        */
    0x52,                                            /* push edx                  */
    0xE8, 0x00, 0x00, 0x00, 0x00,                    /* call the world loader     */
    0x83, 0xC4, 0x04,                                /* add esp,4                 */
    0xA3, 0x00, 0x00, 0x00, 0x00                     /* mov [the level],eax       */
};
static const uint8_t MSK_LEVEL_LOAD[] = {
    0xFF, 0xFF, 0xFF,
    0xFF,
    0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF,
    0xFF, 0x00, 0x00, 0x00, 0x00
};
_Static_assert(sizeof SIG_LEVEL_LOAD == sizeof MSK_LEVEL_LOAD,
               "the level load pattern and its mask are different lengths");
#define OFFSET_LEVEL_LOAD_CALL 4u

typedef void *(__cdecl *world_load_fn_t)(const char *path);

static struct {
    world_load_fn_t  original;
    level_watch_fn_t on_level;
} watch;

/* Every level load. The path is read before the loader runs, since the engine is free to do what
 * it likes with the buffer afterwards, and the callback runs after it, when whether a world came
 * back is known. */
static void *__cdecl hook_world_load(const char *path)
{
    void *world;

    world = watch.original(path);
    if (watch.on_level != NULL) {
        watch.on_level(path, world != NULL);
    }
    return world;
}

bool level_watch_install(level_watch_fn_t on_level)
{
    uintptr_t pattern;
    uintptr_t call;
    uintptr_t target = 0;

    pattern = signature_find_unique(SIG_LEVEL_LOAD, MSK_LEVEL_LOAD, sizeof SIG_LEVEL_LOAD);
    if (pattern == 0) {
        log_warning("the level load did not resolve, so no map's authored data is ever read");
        return false;
    }
    call = pattern + OFFSET_LEVEL_LOAD_CALL;
    if (!patch_read_call_target(call, &target)) {
        log_warning("no usable call at %08X", (unsigned)call);
        return false;
    }
    watch.original = (world_load_fn_t)target;
    watch.on_level = on_level;
    if (patch_redirect_call(call, (const void *)&hook_world_load) != PATCH_RESULT_OK) {
        log_error("redirecting the level load at %08X failed, nothing patched", (unsigned)call);
        watch.original = NULL;
        return false;
    }
    log_info("the level load at %08X reaches %08X and now reaches this module first",
             (unsigned)call, (unsigned)target);
    return true;
}
