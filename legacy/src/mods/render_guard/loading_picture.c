/* loading_picture.c: the loading picture between two levels reaches the screen.
 *
 * ============================== The report ====================================================
 *
 * Going from one level to the next shows the loading bar and its text on black. The picture is
 * there when a new game starts and when a save is loaded.
 *
 * ============================== The cause =====================================================
 *
 * Opening the loading screen draws the picture into the back buffer, presents it once, and copies
 * the front buffer over the back buffer so that both hold it. The bar is then drawn on top.
 *
 * The menu module draws through a lock, and before it takes the lock it finishes whatever 3-D pass
 * is under way: when its latch says one is, it ends the Direct3D scene and begins a new one. The
 * latch is left set by the last loading screen and stays set through the whole level. Any menu
 * clears it, which is why a new game and a load are fine: both come out of one. A finished level
 * goes straight to the loading screen, so the latch is set, a scene is begun, and nothing ends it
 * before the present.
 *
 * DirectDraw flips all the same. dxwrapper refuses to: it answers DDERR_GENERIC and writes "Device
 * is in scene when attempting to flip!" to its log, once for each level change. The picture is
 * never shown, and the copy that follows puts the old black front buffer over it.
 *
 * ============================== What this does ================================================
 *
 * The present is redirected, and a scene that is still open is ended first, by the engine's own
 * routine. Every later step of the bar begins the scene it needs and ends it again.
 *
 * The fade to black that ended the level is stopped as well. It is held, so it is still on when
 * the loading screen opens and is drawn in the same pass as the picture. Stopping it alone does not
 * bring the picture back. The stop costs nothing: the screen is cleared to black before the pass
 * anyway, and the loading screen stops the same fade itself a few calls later, when it closes its
 * menu. The call redirected for it stands after the menu is opened, so the last frame of the old
 * level is still drawn under the fade.
 */
#include "loading_picture.h"

#include "common/ini.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/patch.h"
#include "common/signature.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* --- ui_progress, 0x004468EF in retail: the bar's fraction cleared, the fog colour set to black
 * by the call at 0x004468FF, and the test of the level index behind it. */
static const uint8_t SIG_OPEN_SCREEN[] = {
    0xC7, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  /* mov [g_loadFraction],0     */
    0x6A, 0x00, 0x6A, 0x00, 0x6A, 0x00,                          /* push 0, three times        */
    0xE8, 0x00, 0x00, 0x00, 0x00,                                /* call std3D_setFogColor     */
    0x83, 0xC4, 0x0C,                                            /* add esp,0xC                */
    0x83, 0x7D, 0x08, 0x00, 0x7D, 0x1F                           /* cmp [levelIndex],0; jge    */
};
static const uint8_t MSK_OPEN_SCREEN[] = {
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_OPEN_SCREEN == sizeof MSK_OPEN_SCREEN,
               "the loading screen pattern and its mask are different lengths");
#define OPEN_SCREEN_CALL_OFFSET 0x10u

/* --- fxfade_stopTint, 0x004393FA in retail: leaves at once when no fade is on, otherwise clears
 * the active word, the kind, the start and the length. */
static const uint8_t SIG_STOP_FADE[] = {
    0x55, 0x8B, 0xEC,
    0x83, 0x3D, 0x00, 0x00, 0x00, 0x00, 0x00,                    /* cmp [active],0             */
    0x75, 0x02, 0xEB, 0x28,
    0xC7, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  /* mov [active],0             */
    0xC7, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  /* mov [kind],0               */
    0xC7, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  /* mov [start],0              */
    0xC7, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  /* mov [length],0             */
    0x5D, 0xC3
};
static const uint8_t MSK_STOP_FADE[] = {
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF
};
_Static_assert(sizeof SIG_STOP_FADE == sizeof MSK_STOP_FADE,
               "the fade stop pattern and its mask are different lengths");
#define STOP_FADE_ACTIVE_TEST  5u
#define STOP_FADE_ACTIVE_STORE 16u

/* --- the end of the same arm, 0x004469A0 in retail: the viewport cleared to black, the 2-D pass,
 * the present at 0x004469BF, and the first arguments of the copy from front to back. */
static const uint8_t SIG_SHOW_PICTURE[] = {
    0x68, 0x00, 0x00, 0x00, 0xFF,                                /* push 0xFF000000            */
    0xE8, 0x00, 0x00, 0x00, 0x00,                                /* call std3D_clearViewport   */
    0x83, 0xC4, 0x04,
    0xA1, 0x00, 0x00, 0x00, 0x00,                                /* mov eax,[g_frameDelta]     */
    0x50, 0x6A, 0x15, 0x6A, 0x00,                                /* push eax, 0x15, 0          */
    0xE8, 0x00, 0x00, 0x00, 0x00,                                /* call module_broadcastDt    */
    0x83, 0xC4, 0x0C,
    0xE8, 0x00, 0x00, 0x00, 0x00,                                /* call stdDisplay_present    */
    0x6A, 0x00, 0x6A, 0x00, 0x6A, 0x00, 0x6A, 0x00               /* push 0, four times         */
};
static const uint8_t MSK_SHOW_PICTURE[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF,
    0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF,
    0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_SHOW_PICTURE == sizeof MSK_SHOW_PICTURE,
               "the present pattern and its mask are different lengths");
#define SHOW_PICTURE_CALL_OFFSET 0x1Fu

/* --- std3D_endScene, 0x00487C00 in retail: the device's EndScene, slot 0x28, and the word that
 * says a scene is open cleared. */
static const uint8_t SIG_END_SCENE[] = {
    0xA1, 0x00, 0x00, 0x00, 0x00,                                /* mov eax,[device]           */
    0x50, 0x8B, 0x08,
    0xFF, 0x51, 0x28,                                            /* call [ecx+0x28]            */
    0xC7, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  /* mov [in scene],0           */
    0xC3
};
static const uint8_t MSK_END_SCENE[] = {
    0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF
};
_Static_assert(sizeof SIG_END_SCENE == sizeof MSK_END_SCENE,
               "the scene end pattern and its mask are different lengths");
#define END_SCENE_WORD_OPERAND 0x0Du

typedef void (__cdecl *stop_fade_fn_t)(void);
typedef void (__cdecl *end_scene_fn_t)(void);
typedef int32_t (__cdecl *present_fn_t)(void);
typedef int32_t (__cdecl *set_fog_colour_fn_t)(int32_t red, int32_t green, int32_t blue);

static struct {
    stop_fade_fn_t      stop_fade;
    set_fog_colour_fn_t set_fog_colour;
    uintptr_t           active_cell;
    end_scene_fn_t      end_scene;
    present_fn_t        present;
    uintptr_t           in_scene_cell;
} picture;

static int32_t __cdecl hook_open_screen(int32_t red, int32_t green, int32_t blue)
{
    uint32_t active = 0;
    bool     known = memory_try_read_u32(picture.active_cell, &active);

    log_info("the loading screen opens and %s", !known ? "the fade could not be read"
             : active != 0u ? "a fade was still on, stopped" : "no fade is on");
    picture.stop_fade();
    return picture.set_fog_colour(red, green, blue);
}

static int32_t __cdecl hook_show_picture(void)
{
    uint32_t in_scene = 0;
    int32_t  shown;
    bool     open = memory_try_read_u32(picture.in_scene_cell, &in_scene) && in_scene != 0u;

    if (open) {
        picture.end_scene();
    }
    shown = picture.present();
    log_info("the loading picture is presented%s: %s",
             open ? ", after a scene that was still open was ended" : " with no scene open",
             shown != 0 ? "done" : "REFUSED, so the bar stands on black");
    return shown;
}

/* The scene that is still open when the picture is presented. */
static void show_picture_install(void)
{
    uintptr_t arm = signature_find_unique(SIG_SHOW_PICTURE, MSK_SHOW_PICTURE,
                                          sizeof SIG_SHOW_PICTURE);
    uintptr_t end = signature_find_unique(SIG_END_SCENE, MSK_END_SCENE, sizeof SIG_END_SCENE);
    uintptr_t call;
    uintptr_t target = 0;
    uint32_t  word = 0;

    if (arm == 0 || end == 0) {
        log_warning("%s did not resolve, so the loading picture between levels stays hidden",
                    arm == 0 ? "the loading screen's present" : "the scene's end");
        return;
    }
    call = arm + SHOW_PICTURE_CALL_OFFSET;
    if (!memory_try_read_u32(end + END_SCENE_WORD_OPERAND, &word) ||
        !memory_is_inside_image(word, sizeof word) || !patch_read_call_target(call, &target)) {
        log_warning("the loading screen's present at %08X or the scene's end at %08X does not "
                    "read as expected, so both are left alone", (unsigned)call, (unsigned)end);
        return;
    }
    picture.end_scene     = (end_scene_fn_t)end;
    picture.present       = (present_fn_t)target;
    picture.in_scene_cell = word;
    if (patch_redirect_call(call, (const void *)hook_show_picture) != PATCH_RESULT_OK) {
        log_warning("the loading screen's present at %08X could not be redirected",
                    (unsigned)call);
        return;
    }
    log_info("the loading screen ends a scene that is still open before it presents its picture: "
             "the call at %08X, the scene's end at %08X", (unsigned)call, (unsigned)end);
}

/* The fade that is still on when the loading screen opens. */
static void stop_fade_install(void)
{
    uintptr_t screen;
    uintptr_t fade;
    uintptr_t call;
    uintptr_t target = 0;
    uint32_t  tested = 0;
    uint32_t  stored = 0;

    screen = signature_find_unique(SIG_OPEN_SCREEN, MSK_OPEN_SCREEN, sizeof SIG_OPEN_SCREEN);
    fade   = signature_find_unique(SIG_STOP_FADE, MSK_STOP_FADE, sizeof SIG_STOP_FADE);
    if (screen == 0 || fade == 0) {
        log_warning("%s did not resolve, so the fade that ends a level is left as it is",
                    screen == 0 ? "the loading screen" : "the fade's stop");
        return;
    }
    call = screen + OPEN_SCREEN_CALL_OFFSET;
    if (!memory_try_read_u32(fade + STOP_FADE_ACTIVE_TEST, &tested) ||
        !memory_try_read_u32(fade + STOP_FADE_ACTIVE_STORE, &stored) || tested != stored ||
        !memory_is_inside_image(tested, sizeof tested) ||
        !patch_read_call_target(call, &target)) {
        log_warning("the loading screen at %08X or the fade's stop at %08X does not read as "
                    "expected, so both are left alone", (unsigned)screen, (unsigned)fade);
        return;
    }
    picture.stop_fade      = (stop_fade_fn_t)fade;
    picture.set_fog_colour = (set_fog_colour_fn_t)target;
    picture.active_cell    = tested;
    if (patch_redirect_call(call, (const void *)hook_open_screen) != PATCH_RESULT_OK) {
        log_warning("the loading screen's call at %08X could not be redirected", (unsigned)call);
        return;
    }
    log_info("the loading screen stops a fade that is still on before it draws its picture: the "
             "call at %08X, the fade's stop at %08X", (unsigned)call, (unsigned)fade);
}

void loading_picture_install(void)
{
    if (!ini_read_bool("render_guard", "ShowLoadingPicture", true)) {
        log_info("ShowLoadingPicture is off: the loading screen between levels is left as it is");
        return;
    }
    show_picture_install();
    stop_fade_install();
}
