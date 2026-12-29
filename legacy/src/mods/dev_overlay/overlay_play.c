/* overlay_play.c: see overlay_play.h. */
#include "overlay_play.h"

#include "focus_pause.h"
#include "overlay_input.h"
#include "overlay_key_name.h"
#include "overlay_row_fill.h"
#include "play_values.h"
#include "quick_load.h"

#include "common/text.h"

#include <windows.h>

/* The DLL that plays the films reads the key, so without it the switch would do nothing. */
static bool plays_films(void)
{
    return GetModuleHandleA("fmv_player.dll") != NULL;
}

static void key_row(bool capturing, overlay_row_t *out)
{
    int32_t key = quick_load_key();

    out->kind = OVERLAY_ROW_HOTKEY;
    overlay_row_label(out->label, "Quick load key");
    out->available = quick_load_is_available();
    if (capturing) {
        text_format(out->value, sizeof out->value, "...");
    } else if (key != 0) {
        overlay_key_name(key, out->value, sizeof out->value);
    } else {
        text_format(out->value, sizeof out->value, "Set");
    }
}

static void switch_row(const char *label, play_switch_t which, bool offered, overlay_row_t *out)
{
    out->kind = OVERLAY_ROW_CHEAT;
    overlay_row_label(out->label, label);
    out->on        = play_switch_get(which);
    out->available = offered;
}

void overlay_play_row(uint32_t slot, bool capturing, overlay_row_t *out)
{
    if (out == NULL) {
        return;
    }
    overlay_row_defaults(out);
    switch (slot) {
    case OVERLAY_PLAY_QUICK_LOAD:
        out->kind = OVERLAY_ROW_ACTION;
        overlay_row_label(out->label, "Quick load");
        out->available = quick_load_is_available();
        return;
    case OVERLAY_PLAY_QUICK_KEY:
        key_row(capturing, out);
        return;
    case OVERLAY_PLAY_QUICK_NOTE:
        out->kind = OVERLAY_ROW_INFO;
        overlay_row_label(out->label, "    F5 is the game's own quick save");
        out->available = false;   /* a note, never clicked */
        return;
    case OVERLAY_PLAY_PAUSE_AWAY:
        switch_row("Pause when you click away", PLAY_PAUSE_AWAY, focus_pause_is_available(), out);
        return;
    case OVERLAY_PLAY_SKIP_LOGOS:
        switch_row("Skip the logo films at the start", PLAY_SKIP_LOGOS, plays_films(), out);
        return;
    default:
        return;
    }
}

bool overlay_play_toggle(uint32_t slot)
{
    switch (slot) {
    case OVERLAY_PLAY_QUICK_LOAD:
        if (!quick_load_is_available()) {
            return false;
        }
        /* The panel holds the game still, and a load needs it running, so the panel goes first. */
        overlay_input_close();
        quick_load_ask();
        return true;
    case OVERLAY_PLAY_PAUSE_AWAY:
        return focus_pause_is_available() &&
               play_switch_set(PLAY_PAUSE_AWAY, !play_switch_get(PLAY_PAUSE_AWAY));
    case OVERLAY_PLAY_SKIP_LOGOS:
        return plays_films() &&
               play_switch_set(PLAY_SKIP_LOGOS, !play_switch_get(PLAY_SKIP_LOGOS));
    default:
        return false;             /* the key, which the model binds, and the note */
    }
}

bool overlay_play_bind(uint32_t slot, int32_t virtual_key)
{
    return slot == (uint32_t)OVERLAY_PLAY_QUICK_KEY && quick_load_key_bind(virtual_key);
}
