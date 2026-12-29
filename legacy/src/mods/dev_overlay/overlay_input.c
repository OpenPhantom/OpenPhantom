/* SIZE NOTE. Over six hundred lines, and it was already over before the key this panel opens on
 * became something a player can rebind. What is long is the account of the window procedure: which
 * messages the game reads and which it does not, why a key has to be swallowed rather than passed
 * on, and what Alt does to a message that looks like an ordinary keypress.
 *
 * One seam has been taken: getting around the panel with the keyboard, the arrows, Home, End,
 * Return and the two page keys, went to overlay_keys.c when it was added, because it touches none
 * of this file's state. It reads the model and the layout and hands back whether it took the key.
 *
 * The seam, if it grows again, is the pointer and click handling, which shares only the detour
 * with the keyboard half. It is not free: the drag lives in the same state as the panel's open
 * flag and the pad's button, and those are read on both sides of that line.
 */
/* overlay_input.c: one detour that opens the panel, drives it, and locks the game while it is up.
 *
 * ==============================================================================================
 * The site
 *
 * The engine registers one function to see its window messages and hands it every one of them. It
 * is where the shipped game opens its own cheat console, on backspace. Retail WMAIN.EXE, 829,952
 * bytes, ImageBase 0x400000, at 0x0043F603:
 *
 *   0043F603  55 8B EC                 push ebp; mov ebp,esp
 *   0043F606  83 EC 08                 sub esp,8
 *   0043F609  C7 45 FC 00 00 00 00     the result, cleared
 *   0043F610  83 3D 3C A4 86 00 00     cmp [0086A43C],0     ; a movie is playing
 *   0043F617  74 07 / 33 C0 / E9 ..    if so, answer zero and do nothing
 *   0043F620  81 7D 0C 00 01 00 00     cmp [ebp+0x0C],0x100 ; the message, against WM_KEYDOWN
 *   0043F641  83 3D B4 cf 6C 00 00     cmp [006CCFB4],0     ; the modal cell
 *   0043F648  74 04                    a RAISED cell jumps past the result and answers 0
 *
 * Two things come out of that listing and both are load bearing.
 *
 * The arguments are at [ebp+8], [ebp+0x0C], [ebp+0x10] and [ebp+0x14], and the function ends in a
 * plain `ret` rather than `ret 0x10`, so it is cdecl and the caller cleans. It also answers a
 * value, in eax, out of [ebp-4], and a detour that dropped that answer would hand the engine
 * whatever happened to be in the register.
 *
 * The dispatcher that calls it pushes FIVE arguments and cleans 0x14, not four: ahead of these
 * four it pushes the address of a local that carries the result back when the hook answers non
 * zero. Reading only four is safe under cdecl, since the caller cleans and the fifth simply is not
 * looked at, but the fifth exists and this used to claim it did not.
 *
 * The modal cell is right there in the body, so its address is read out of the matched bytes rather
 * than written down. It is NOT raised: see the note beside set_open for the census and the branch
 * that show why raising it would do the opposite of what it looks like. It is resolved because a
 * pattern that finds it has landed on the right function, which is worth having on its own.
 *
 * ==============================================================================================
 * What this does and does not stop, because the first version claimed too much
 *
 * Answering a message here instead of passing it on stops everything the engine drives FROM window
 * messages. That is the cheat console, the pause, and the menu keys.
 *
 * It does NOT stop gameplay. Movement, turning and firing are polled from DirectInput, in a layer
 * that never looks at the message queue, so the player keeps moving with the panel open. The game's
 * own cheat console does not stop it either: it pumps whole frames inside its own loop and the
 * world runs on behind the box. There is no ready made input lock in this engine to borrow, and
 * pretending otherwise in a comment is worse than saying so.
 *
 * The pointer comes from the system cursor, which is where the game's own menu pointer comes from,
 * and is mapped from the window's client pixels into the picture the engine draws. Those two are
 * usually the same size and the mapping is then the identity.
 * ============================================================================================ */
#include "overlay_input.h"

#include "cheats_original_actions.h"
#include "input_freeze.h"
#include "input_owner.h"
#include "overlay_choice.h"
#include "overlay_draw.h"
#include "overlay_keys.h"
#include "overlay_layout.h"
#include "overlay_model.h"
#include "overlay_notice.h"
#include "overlay_slider.h"
#include "quick_load.h"
#include "spawn_mode.h"

#include "common/detour.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/signature.h"

#include <windows.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* --- 0x0043F603, sixty nine bytes, reaching as far as the modal cell so that one match yields both
 * the function to sit in front of and the cell to raise. The four address bearing fields are
 * masked. */
static const uint8_t SIG_KEY_HOOK[] = {
    0x55, 0x8B, 0xEC,                                      /* push ebp; mov ebp,esp   */
    0x83, 0xEC, 0x08,                                      /* sub esp,8               */
    0xC7, 0x45, 0xFC, 0x00, 0x00, 0x00, 0x00,              /* result = 0              */
    0x83, 0x3D, 0x00, 0x00, 0x00, 0x00, 0x00,              /* cmp [movie],0           */
    0x74, 0x07,                                            /* jz  +7                  */
    0x33, 0xC0,                                            /* xor eax,eax             */
    0xE9, 0x00, 0x00, 0x00, 0x00,                          /* jmp out                 */
    0x81, 0x7D, 0x0C, 0x00, 0x01, 0x00, 0x00,              /* cmp [ebp+0x0C],0x100    */
    0x74, 0x18,                                            /* jz  +0x18               */
    0x8B, 0x45, 0x14, 0x50,                                /* push lParam             */
    0x8B, 0x4D, 0x10, 0x51,                                /* push wParam             */
    0x8B, 0x55, 0x0C, 0x52,                                /* push msg                */
    0xE8, 0x00, 0x00, 0x00, 0x00,                          /* call the default path   */
    0x83, 0xC4, 0x0C,                                      /* add esp,0x0C            */
    0x33, 0xC0,                                            /* xor eax,eax             */
    0xEB, 0x6F,                                            /* jmp out                 */
    0x83, 0x3D, 0x00, 0x00, 0x00, 0x00, 0x00               /* cmp [the modal cell],0  */
};
static const uint8_t MSK_KEY_HOOK[] = {
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0xFF,
    0xFF, 0xFF,
    0xFF, 0xFF,
    0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0x00,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF,
    0xFF, 0x00,
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0xFF
};
_Static_assert(sizeof(SIG_KEY_HOOK) == sizeof(MSK_KEY_HOOK),
               "the key hook pattern and its mask are different lengths");
#define OFFSET_MODAL_CELL   64u
#define KEY_HOOK_PROLOGUE    6u

/* The window messages this reads. Spelled out rather than pulled from a system header, because the
 * engine compares against the same literals and the pattern above carries 0x100 as bytes. */
#define MSG_KEY_DOWN        0x0100
#define MSG_SYS_KEY_DOWN    0x0104
#define MSG_CHAR            0x0102
#define MSG_MOUSE_MOVE      0x0200
#define MSG_LEFT_BUTTON     0x0201
#define MSG_LEFT_BUTTON_UP  0x0202
#define MSG_RIGHT_BUTTON    0x0204
#define MSG_RIGHT_BUTTON_UP 0x0205
#define MSG_MIDDLE_BUTTON   0x0207
#define MSG_MOUSE_WHEEL     0x020A
#define KEY_ESCAPE          0x1B
#define KEY_BACKSPACE       0x08
#define KEY_RETURN          0x0D
#define KEY_PAGE_UP         0x21
#define KEY_PAGE_DOWN       0x22
#define KEY_UP              0x26
#define KEY_DOWN            0x28
#define KEY_LEFT            0x25
#define KEY_RIGHT           0x27
#define KEY_HOME            0x24
#define KEY_END             0x23

/* The key that opens the panel, and why two of them are accepted by default.
 *
 * The key wanted is the one directly below Escape, where developer consoles have lived for
 * decades. Which virtual key that is depends on the keyboard: on a German layout it is the caret
 * key and reports as 0xDC, on a British or American one the same physical key carries a backtick
 * and reports as 0xC0. Neither is more correct than the other, so both open the panel unless the
 * ini names one.
 *
 * They cannot collide with anything: the shipped game binds no key in that range. */
#define KEY_BELOW_ESCAPE_DE 0xDC   /* caret, German and most continental layouts */
#define KEY_BELOW_ESCAPE_US 0xC0   /* backtick, British and American layouts      */

/* Both key messages, because OpenKey can name a system key.
 *
 * Windows sends the function keys as WM_SYSKEYDOWN rather than WM_KEYDOWN, on their own and with no
 * modifier held, because they can reach for a window's menu bar. A handler watching only WM_KEYDOWN
 * never sees them and says nothing, because every other part of the install succeeded. That cost
 * this feature a round, back when the default key was F10.
 *
 * The key below Escape needs only WM_KEYDOWN, but OpenKey takes any virtual key, so both are
 * accepted. The engine's own handler compares against WM_KEYDOWN alone. */
static bool is_key_down(int32_t message)
{
    return message == MSG_KEY_DOWN || message == MSG_SYS_KEY_DOWN;
}

/* F6, chosen because the retail default key table binds every other key this panel might have
 * taken and does not bind this one. F5 was the obvious candidate and is taken: it is CONTROL_FN_09,
 * read by the player's own weapons and force handler. Since the game reads its keys as DirectInput
 * scancodes and never sees the messages this file hooks, a shared key would do both things at once
 * rather than one of them, so an unbound key is the only safe default. F4 was also unavailable,
 * being the free camera's own way out, and F12 was avoided because Steam takes screenshots with it.
 */
#define OPEN_KEY_FUNCTION 0x75

/* Zero means the default, which is F6 OR whatever sits below Escape on this keyboard. Three keys
 * rather than one because the key below Escape has been the way in since this panel existed and
 * removing it would strand anyone used to it, while by itself it cannot cover a layout where that
 * key is neither the backtick nor the caret. F6 is the same on every keyboard there is. */
static int32_t configured_key;

static bool is_open_key(int32_t wparam)
{
    if (configured_key != 0) {
        return wparam == configured_key;
    }
    return wparam == OPEN_KEY_FUNCTION ||
           wparam == KEY_BELOW_ESCAPE_DE || wparam == KEY_BELOW_ESCAPE_US;
}

void overlay_input_set_key(int32_t virtual_key)
{
    configured_key = virtual_key;
}

bool overlay_input_opens_on(int32_t virtual_key)
{
    return is_open_key(virtual_key);
}

/* The engine answers zero for a message it did not act on and non-zero for one it consumed. The
 * panel answers consumed for everything it sees while it is open, so the game never sees it. */
#define HANDLED             1

typedef int32_t (__cdecl *key_hook_fn_t)(uint32_t window, int32_t message,
                                         int32_t wparam, uint32_t lparam);

typedef struct overlay_input_state {
    bool              installed;
    uintptr_t         site;              /* the message hook, once resolved */
    uint32_t          modal;             /* the cell read out of it, as proof */
    bool              open;
    bool              saw_a_message;
    bool              search_focused;    /* whether a click has landed in the search field yet */
    detour_t          detour;
    key_hook_fn_t     original;
    HWND              window;
    float             pointer_x;
    float             pointer_y;

    /* A drag is held across frames because the pointer is read from the system cursor once a
     * frame rather than from a mouse-move message, so it is "the button is still down and this
     * row is still the one" rather than a stream of events. What is being dragged, and where, is
     * overlay_slider.c's: every hand that can move a track writes through the one throttle there,
     * and this file used to keep a second copy of that state. */
    bool              pad_held;           /* the pad's A is down: the left button, for the drag */
    bool              pointer_hidden;     /* the pad's right stick is over; see the header */
} overlay_input_state_t;

static overlay_input_state_t input_state;

/* ============================================================================================ */

/* The modal cell is NOT touched. That is a correction.
 *
 * It was raised here on the belief that it is what stops the engine listening. A byte census
 * says otherwise on both counts. The cell at the operand this file resolves has exactly three
 * references in the whole code section: a store of literal 1 and a store of literal 0, both inside
 * the game's own cheat console, and the one read in the hook. So it is a flag, not a count, and the
 * console is its only writer. Menus do not raise it.
 *
 * And raising it does the opposite of what was assumed. The read is
 * `cmp [cell],0 / jz +4 / xor eax,eax / jmp` and that jump lands one instruction PAST the load of
 * the result, so a raised cell makes the hook answer zero, which in this hook's contract means
 * "not handled, pass it on". Raising it swallows nothing; all it does is stop backspace opening
 * the console and Escape pausing.
 *
 * Worse, the console pumps frames inside its own loop, so the panel can be opened while the console
 * is up. Dropping the cell back to zero on close would then clear a flag the console had raised and
 * still needs.
 *
 * The panel swallows the messages it wants by answering them itself, which needs no cell at all.
 * The address is still resolved, because it is what proves the pattern landed on the right
 * function, and the log still names it. */
/* Who has the pointer, the wheel and the picture is input_owner.c's one answer, and so is the
 * free camera's hold on the panel: while the camera flies, the two keys that would close the panel
 * hide it instead (the reasoning is there, where the hiding now lives). A programmatic close is not
 * gated: a level skip and a failed paint use it, and both are the panel getting out of the way of
 * something worse. */
static void set_open(bool open)
{
    input_state.open = open;
    input_owner_panel_opened();
    input_state.search_focused = false;   /* every open starts unfocused; see the header comment
                                            * on overlay_input_search_focused() for why */
    input_freeze_hold(INPUT_FREEZE_PANEL, open);
    /* The freeze stops the player being given orders; the pause stops the world carrying on
       regardless. Both, because either alone leaves half the game running. The pause follows the
       owner (input_owner.c): the panel, the free camera and a placement mode hold it, the mode
       lets the world run while a copy it placed settles, and a session never takes it. */
    (void)input_owner_sync();
    if (!open) {
        /* AFTER the freeze is released, not before: a queued play-as swap has its own precondition
         * that reads as unmet while the player is suspended, and this call has just ended that
         * suspension. See cheats_original_actions.h's note on invoke() for why the swap is
         * queued rather than run the moment its row is pressed. */
        cheats_original_actions_apply_pending();
        /* What was half done goes; where the player was stays. A panel that forgot its tab, its
         * folds, its search and its scroll on every close charged the same four or five steps for
         * every look at one setting, and looking at a setting in the game is what this panel is
         * for. Nothing kept can go stale: the rows are built again from the engine on the next
         * picture, and what a session takes away is decided there too. */
        overlay_model_forget_edits();
        return;
    }
    overlay_input_update_pointer();     /* start where the cursor already is */
}

void overlay_input_close(void)
{
    if (input_state.open) {
        set_open(false);
    }
}

bool overlay_input_is_open(void)
{
    return input_state.open;
}

bool overlay_input_is_hidden(void)
{
    return input_owner_hides_panel(input_owner_now());
}

/* The pointer comes from the system cursor, which is where the game's own menu pointer comes from.
 *
 * The first attempt integrated the device deltas the game was being denied. It moved, but it was
 * not usable: a relative stream has no home position, it drifts, and its speed is a number somebody
 * has to guess. The engine does not do that for its own menu pointer either. It takes the system
 * cursor's position and works from that, so the blue pointer in the front end behaves like a
 * pointer and not like a stick.
 *
 * So this does the same. The cursor keeps moving while the panel is open, because the panel is not
 * a window and takes nothing away from it, and the position is simply mapped into the panel's own
 * space. There is no speed to tune and nothing to drift. */
/* The wheel, once a frame, and only while the panel owns it (input_owner.c).
 *
 * It consumes the same accumulator the free camera's fly speed and the placement mode's turn read.
 * That is not a clash: whichever of them owns the wheel takes the notches, and none of them ever
 * sees another's.
 *
 * One notch is WHEEL_DELTA, 120. Three rows a notch is the shape Windows itself uses by default and
 * it reads about right against a row this tall. */
#define WHEEL_NOTCH   120
#define ROWS_PER_NOTCH  3

void overlay_input_update_scroll(void)
{
    const int32_t delta = input_owner_take_wheel();

    if (delta != 0) {
        /* Away from the player scrolls UP the list, which is the direction every other list on the
         * machine moves. */
        overlay_model_scroll_by(-(delta / WHEEL_NOTCH) * ROWS_PER_NOTCH);
    }
}

/* The drag is over: whatever the hand settled on reaches the file now, throttle or not. */
static void end_drag(void)
{
    overlay_slider_let_go(OVERLAY_SLIDER_POINTER);
}

static void update_drag(void)
{
    const int32_t row = overlay_slider_row(OVERLAY_SLIDER_POINTER);
    float         fraction;

    if (row < 0) {
        return;
    }
    /* The button is polled rather than trusted to arrive as a message: the panel swallows input and
     * a button-up can be delivered to a window that is not this one, which would otherwise leave a
     * handle stuck to the pointer for the rest of the session. */
    if ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) == 0 && !input_state.pad_held) {
        end_drag();
        return;
    }

    /* Mapped from the pointer's CURRENT position against the row the drag started on, not against
     * whatever row is under the pointer now. Dragging off the row sideways or vertically keeps
     * driving the handle it grabbed, as every slider does, so a drag never jumps to the row below
     * when the hand wanders. */
    if (overlay_draw_slider_fraction(row, input_state.pointer_x, &fraction)) {
        overlay_slider_move(OVERLAY_SLIDER_POINTER, fraction, (uint32_t)GetTickCount());
    }
}

void overlay_input_update_pointer(void)
{
    POINT cursor;
    RECT  client;
    float screen_w = 0.0f;
    float screen_h = 0.0f;
    if (!input_state.open || input_state.window == NULL) {
        return;
    }
    if (!GetCursorPos(&cursor) || !ScreenToClient(input_state.window, &cursor)) {
        return;
    }
    if (!GetClientRect(input_state.window, &client) ||
        client.right <= client.left || client.bottom <= client.top) {
        return;
    }

    /* Two rectangles, and they are not the same one. The window's client area is in desktop pixels
     * and can be any size; the engine draws into a picture of its own chosen size. The panel lives
     * in the second, so the pointer is mapped from the first into it. They are usually equal and
     * the mapping is then the identity, so getting this wrong was invisible until the panel moved
     * out of its old fixed size box and the pointer stayed behind in it. */
    if (!overlay_draw_screen(&screen_w, &screen_h)) {
        return;
    }
    {
        float x = (float)(cursor.x - client.left)
                * (screen_w / (float)(client.right - client.left));
        float y = (float)(cursor.y - client.top)
                * (screen_h / (float)(client.bottom - client.top));

        if (x < 0.0f) { x = 0.0f; }
        if (y < 0.0f) { y = 0.0f; }
        if (x > screen_w) { x = screen_w; }
        if (y > screen_h) { y = screen_h; }

        /* A hand on the mouse takes the current row back from the keyboard, so the panel never
         * highlights two rows at once. A whole pixel of movement, because the cursor's position is
         * read again every frame and an idle mouse does not always report the same number twice.
         *
         * Not while a number is being typed into: the panel is in that row's mode until the
         * edit ends, the row has to stay the current one for the sideways keys to act on, and
         * a wireless mouse reports a pixel of drift on a desk nobody is touching. */
        if (!overlay_model_is_editing_value() &&
            (x - input_state.pointer_x > 1.0f || input_state.pointer_x - x > 1.0f ||
             y - input_state.pointer_y > 1.0f || input_state.pointer_y - y > 1.0f)) {
            overlay_model_set_selected(-1);
        }
        input_state.pointer_x = x;
        input_state.pointer_y = y;
    }

    /* AFTER the pointer has moved, because a drag is entirely a function of where it now is. */
    update_drag();
}

void overlay_input_pointer(float *out_x, float *out_y)
{
    if (out_x != NULL) { *out_x = input_state.pointer_x; }
    if (out_y != NULL) { *out_y = input_state.pointer_y; }
}

bool overlay_input_search_focused(void)
{
    return input_state.search_focused;
}

/* ============================================================================================ */

static void click(float x, float y)
{
    int32_t tab;
    int32_t row;

    /* BEFORE anything is acted on: whatever the panel last turned down goes, and if this click is
     * turned down as well its own sentence takes its place. A band that expired by itself would
     * change the panel under a pointer that stood still (overlay_notice.h). */
    overlay_notice_act();

    /* A click anywhere ends the search box's focus except a click ON it, which starts it. That is
     * the click-to-type rule entire: typing goes into the box only between these two moments,
     * never just because the panel is open. The jump-scale edit follows the same rule via the
     * unconditional cancel below; it is cancelled on every click, then immediately re-armed by
     * overlay_model_activate() a few lines down if and only if the click actually landed back on
     * its own row, the "click it again to redo it" shape that row already has. */
    if (overlay_draw_search_at(x, y)) {
        input_state.search_focused = true;
        overlay_model_value_cancel();
        return;
    }
    input_state.search_focused = false;
    overlay_model_value_cancel();
    overlay_model_set_selected(-1);   /* the pointer decides which row is current now */

    tab = overlay_draw_tab_at(x, y);
    if (tab >= 0) {
        overlay_model_set_tab((overlay_tab_t)tab);
        overlay_model_rebuild();
        return;
    }
    /* The Default at the end of a track row, before the track itself: the two boxes do not
     * overlap, but a grab is allowed a little outside each end of the track and that slack
     * reaches into the button. It runs through overlay_model_activate(), which is where
     * pressing a row lives, so the click and Return are one rule. */
    {
        const int32_t on_default = overlay_draw_default_at(x, y);

        if (on_default >= 0) {
            (void)overlay_model_activate((uint32_t)on_default);
            overlay_model_rebuild();
            return;
        }
    }

    /* BEFORE the row activation below, because a slider row's track and its chip are two targets on
     * one row and the track is the one being pointed at. Landing on the chip still falls through to
     * activate and opens the number for typing, which is the other way to set it. */
    {
        float   fraction;
        int32_t track = overlay_draw_slider_at(x, y, &fraction);

        if (track >= 0) {
            overlay_slider_grab(OVERLAY_SLIDER_POINTER, track, fraction,
                                (uint32_t)GetTickCount());
            return;
        }
    }

    /* And before it for the same reason: a row of segments has one target per word, and a click
     * on one of them picks that word. A click on the same row anywhere else falls through, where
     * the model turns it down: a row whose choice is already on screen has nothing to open. */
    {
        int32_t segment = -1;
        int32_t picked = overlay_draw_segment_at(x, y, &segment);

        if (picked >= 0 && segment >= 0) {
            overlay_row_t on_it;

            if (overlay_model_row((uint32_t)picked, &on_it) &&
                overlay_choice_pick(&on_it, (uint32_t)segment)) {
                overlay_model_rebuild();
            }
            return;
        }
    }

    row = overlay_draw_row_at(x, y);
    if (row >= 0) {
        overlay_row_t on_it;

        /* A track row has exactly two targets, the track and the Default at the end of it, and
         * both were tested above. A click that landed on neither landed on the indent or in the
         * gap beside the number, and the row's own press IS the Default, so letting it fall
         * through here would put a setting back because somebody missed the handle. */
        if (overlay_model_row((uint32_t)row, &on_it) && on_it.kind == OVERLAY_ROW_SLIDER) {
            return;
        }
        (void)overlay_model_activate((uint32_t)row);
        overlay_model_rebuild();
    }
}

static bool handle(int32_t message, int32_t wparam, uint32_t lparam)
{
    /* The pointer no longer comes out of the message, so its coordinates are not read. It stays in
     * the signature because the caller has it and a later reader of this file would otherwise
     * wonder where it went. */
    (void)lparam;

    if (is_key_down(message)) {
        /* What is deliberately not swallowed. Alt+F4 and Alt+Tab belong to the system and to the
         * person at the keyboard, not to a panel: a modal overlay that can trap somebody in a full
         * screen game is a worse defect than any it fixes. Both arrive with the alt bit set in the
         * message's own context, bit 29 of the flags, and that bit is what MSG_SYS_KEY_DOWN means,
         * so the test is simply to hand a system key combination back untouched. Escape closes the
         * panel and is handled below rather than passed on, which is the same thing from the
         * user's side. */
        if (message == MSG_SYS_KEY_DOWN && !is_open_key(wparam)) {
            return false;
        }
        /* The keyboard's door, and it is here rather than in overlay_keys.c because the key
         * capture and the typed value below are both answered before the navigation is: a band
         * cleared after those would be cleared after the sentence they put up. */
        overlay_notice_act();
        /* A hotkey row is waiting for exactly this. Checked before Escape and everything else
         * below, on purpose: whatever key arrives while capturing IS the binding, including
         * Escape itself, rather than closing the panel or being swallowed as ordinary navigation.
         * Predictable this way, with no separate list of keys a capture refuses to accept, and a
         * player who binds something inconvenient can simply click the row again to rebind it. */
        if (overlay_model_is_capturing_hotkey()) {
            overlay_model_capture_hotkey(wparam);
            overlay_model_rebuild();
            return true;
        }
        /* Checked before Escape and everything else below, same priority as the hotkey capture
         * just above and for the same reason: while a value is being typed, Enter/Escape/Backspace
         * belong to THAT field (commit/cancel/delete a digit), not to the panel (close) or the
         * search box (whose own backspace arm is further down and gated on a focus this is not). */
        if (overlay_model_is_editing_value()) {
            if (wparam == KEY_RETURN) {
                overlay_model_value_commit();
                overlay_model_rebuild();
                return true;
            }
            if (wparam == KEY_ESCAPE) {
                overlay_model_value_cancel();
                overlay_model_rebuild();
                return true;
            }
            if (wparam == KEY_BACKSPACE) {
                overlay_model_value_backspace();
                overlay_model_rebuild();
                return true;
            }
            if (wparam != KEY_LEFT && wparam != KEY_RIGHT) {
                return true;  /* everything else is swallowed, same as the panel-wide lock below */
            }
            /* The two sideways keys are the value row's own as well. Pressing one is a
             * decision to nudge the number rather than type it, so the half typed text is
             * dropped and the key goes on to the navigation below, which steps the row it
             * is on. Swallowed here, the sideways keys did nothing at all in the state a
             * player reaches by clicking the number they mean to change, which is the most
             * likely way of reaching one. */
            overlay_model_value_cancel();
            overlay_model_rebuild();
        }
        /* The placement mode's keys, after the two captures above and before the panel's own:
         * in the mode Escape leaves the mode and not the panel, and its key enters it from the
         * panel. */
        if (spawn_mode_key(wparam)) {
            return true;
        }
        /* Getting around the panel: the arrows, Home, End, Return and the two page keys, in
         * overlay_keys.c. The machine that needs them most is the one with the smallest screen,
         * and on a Steam Deck there is no wheel at all unless somebody has bound one in Steam
         * Input.
         *
         * Placed after the hotkey capture and the value editor above, so binding an arrow to a
         * cheat still works and typing into a field is undisturbed, and before Escape, which
         * means something else again. */
        /* The modifier is read here and handed in, rather than asked for inside
         * overlay_keys.c: that file reads the model and the layout and nothing of Windows,
         * which is what lets a test drive every key it handles. */
        if (overlay_keys_navigate(wparam, !overlay_input_is_hidden(),
                                  (GetKeyState(VK_CONTROL) & 0x8000) != 0)) {
            return true;
        }
        if (wparam == KEY_ESCAPE) {
            if (input_owner_free_camera_holds_panel()) {
                input_owner_toggle_hidden_for_flight();    /* not closed; see input_owner.c */
                return true;
            }
            set_open(false);
            return true;
        }
        if (wparam == KEY_BACKSPACE && input_state.search_focused) {
            overlay_model_search_backspace();
            overlay_model_rebuild();
            return true;
        }
        return true;                       /* everything else is swallowed, which is the lock */
    }

    switch (message) {
    case MSG_CHAR:
        /* Backspace also arrives as a character and would otherwise be appended as one; it is
         * handled above, as a key-down, for both fields, so it is only ever excluded here. Typing
         * reaches either field only once a click has landed on it, see click(), which is also
         * what stops the open key itself leaking in as a character the instant the panel opens: the
         * key-down that opens the panel is handled above and never reaches here, but Windows still
         * queues the matching WM_CHAR right behind it, and without the focus gate that character
         * had nowhere else to go but into a box nobody had clicked on yet. The value row is checked
         * first because a click that starts editing it also leaves search_focused false, never
         * both true at once, so the order between these two only matters for readability. */
        if (wparam != KEY_BACKSPACE) {
            if (overlay_model_is_editing_value()) {
                overlay_model_value_append((char)wparam);
                overlay_model_rebuild();
            } else if (input_state.search_focused) {
                overlay_model_search_append((char)wparam);
                overlay_model_rebuild();
            }
        }
        return true;

    case MSG_MOUSE_MOVE:
        return true;               /* swallowed; the pointer comes from the system cursor */

    case MSG_LEFT_BUTTON:
        /* The panel's own position, not the one in the message: the game recentres the system
         * pointer while it plays, so a click's coordinates say nothing about where the panel's
         * pointer was drawn. In the placement mode the click places, and the panel is not there. */
        if (!spawn_mode_button(message)) {
            click(input_state.pointer_x, input_state.pointer_y);
        }
        return true;

    case MSG_RIGHT_BUTTON:
    case MSG_RIGHT_BUTTON_UP:
    case MSG_MIDDLE_BUTTON:
        /* The placement mode's, and handed on as they always were outside it. */
        return spawn_mode_button(message);

    case MSG_LEFT_BUTTON_UP:
        /* Swallowed like every other pointer message, and it ends a drag. update_drag polls the
         * button as well, so a release delivered somewhere else still ends it; this is the path
         * that ends it on the same frame rather than on the next one. */
        end_drag();
        return true;

    default:
        break;
    }
    return false;
}

/* lParam bit 30: the key was already down when this message was made, so the message is a repeat
 * rather than a press. Named here rather than as a bare 0x40000000 at the one place that reads
 * it. */
#define KEY_WAS_ALREADY_DOWN 0x40000000u

static int32_t __cdecl hook_key(uint32_t window, int32_t message, int32_t wparam, uint32_t lparam)
{
    /* The game's own window, taken from the first message rather than searched for. */
    if (input_state.window == NULL) {
        input_state.window = (HWND)(uintptr_t)window;
    }

    /* Said once, on the first message of the session. It is the only thing that separates "the
     * detour is not being called at all" from "it runs and the key never arrives", and those
     * two need completely different repairs. */
    if (!input_state.saw_a_message) {
        input_state.saw_a_message = true;
        log_info("the message hook is live, first message %04X. Reported once.",
                 (unsigned)message);
    }

    input_owner_observe_wheel(message, wparam);

    if (is_key_down(message) && is_open_key(wparam)) {
        /* Bit 30 of lParam is set when the key was already down, which is Windows repeating it.
         * Without this test, holding the key toggles the panel at the repeat rate, and each of
         * those toggles freezes the game, takes or gives back the pause, applies whatever was
         * pending, rebuilds the model and writes a line to the log. */
        if ((lparam & KEY_WAS_ALREADY_DOWN) != 0u) {
            return HANDLED;
        }
        if (input_state.open && input_owner_free_camera_holds_panel()) {
            input_owner_toggle_hidden_for_flight();
            return HANDLED;
        }
        log_info("the overlay was %s with key %02X",
                 input_state.open ? "closed" : "opened", (unsigned)wparam);
        set_open(!input_state.open);
        if (input_state.open) {
            overlay_model_rebuild();
        }
        return HANDLED;
    }

    /* The placement mode's key opens the panel straight into the mode. */
    if (!input_state.open && is_key_down(message) && spawn_mode_opens_on(wparam)) {
        if ((lparam & KEY_WAS_ALREADY_DOWN) == 0u) {
            log_info("the overlay was opened with key %02X, into the placement mode",
                     (unsigned)wparam);
            set_open(true);
            overlay_model_rebuild();
            spawn_mode_ask(true);
        }
        return HANDLED;
    }

    if (!input_state.open && is_key_down(message) &&
        quick_load_take(wparam, (lparam & KEY_WAS_ALREADY_DOWN) != 0u)) {
        return HANDLED;
    }

    if (input_state.open && handle(message, wparam, lparam)) {
        return HANDLED;
    }

    /* Not ours: hand it on exactly as it arrived, and hand the answer back. Another feature may be
     * chained in front of the original and its answer is the one the engine has to see. */
    return input_state.original(window, message, wparam, lparam);
}

/* ============================================================================================ */

bool overlay_input_resolve(void)
{
    uintptr_t site;
    uint32_t  modal = 0;

    if (input_state.site != 0) {
        return true;
    }

    site = signature_find_detour_target(SIG_KEY_HOOK, MSK_KEY_HOOK, sizeof SIG_KEY_HOOK,
                                        KEY_HOOK_PROLOGUE);
    if (site == 0) {
        log_warning("the engine's window message hook did not resolve, so the overlay has no way "
                    "to be opened and nothing is patched");
        return false;
    }
    if (!memory_read_u32(site + OFFSET_MODAL_CELL, &modal) ||
        !memory_is_inside_image(modal, sizeof(int32_t))) {
        log_warning("the modal cell operand at %08X is not an address inside the image, refused",
                    (unsigned)(site + OFFSET_MODAL_CELL));
        return false;
    }
    input_state.site  = site;
    input_state.modal = modal;
    return true;
}

bool overlay_input_install(void)
{
    if (input_state.installed) {
        return true;
    }
    if (!overlay_input_resolve()) {
        return false;
    }
    if (!detour_install(&input_state.detour, input_state.site, (const void *)&hook_key,
                        KEY_HOOK_PROLOGUE)) {
        log_warning("the window message hook at %08X could not be detoured",
                    (unsigned)input_state.site);
        return false;
    }

    input_state.original = (key_hook_fn_t)input_state.detour.original;
    input_state.installed = true;

    log_info("F6 or the key below Escape opens the overlay, hooked at %08X. While it is open "
             "every message is answered here instead of being passed on, and Alt "
             "combinations are handed back so the game can still be closed or switched away "
             "from. The modal cell at %08X is read as proof this is the right function and "
             "is deliberately not written.",
             (unsigned)input_state.site, (unsigned)input_state.modal);
    return true;
}

void *overlay_input_window(void)
{
    return input_state.open ? (void *)input_state.window : NULL;
}

void overlay_input_set_pointer_hidden(bool hidden)
{
    input_state.pointer_hidden = hidden;
}

bool overlay_input_pointer_hidden(void)
{
    return input_state.pointer_hidden;
}

void overlay_input_pad_press(bool down)
{
    if (down == input_state.pad_held) {
        return;
    }
    input_state.pad_held = down;
    if (!input_state.open) {
        return;
    }
    if (down) {
        if (!spawn_mode_button(MSG_LEFT_BUTTON)) {
            click(input_state.pointer_x, input_state.pointer_y);
        }
    } else {
        end_drag();
    }
}

void overlay_input_pad_escape(void)
{
    if (!input_state.open) {
        return;
    }
    if (overlay_model_is_editing_value()) {
        overlay_model_value_cancel();
        overlay_model_rebuild();
        return;
    }
    if (spawn_mode_key(KEY_ESCAPE)) {
        return;
    }
    if (input_owner_free_camera_holds_panel()) {
        input_owner_toggle_hidden_for_flight();
        return;
    }
    set_open(false);
}

void overlay_input_pad_toggle_open(void)
{
    if (input_state.open && input_owner_free_camera_holds_panel()) {
        input_owner_toggle_hidden_for_flight();
        return;
    }
    log_info("the overlay was %s from the pad", input_state.open ? "closed" : "opened");
    set_open(!input_state.open);
    if (input_state.open) {
        overlay_model_rebuild();
    }
}

