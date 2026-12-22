/* play_values.c: see play_values.h. */
#include "play_values.h"

#include "common/ini.h"
#include "common/session_note.h"

#define SESSION_ASK_MS     250u

typedef struct switch_entry {
    const char *section;
    const char *key;
    bool        standard;   /* what a file without the key means, and what the shipped one says */
} switch_entry_t;

static const switch_entry_t SWITCHES[PLAY_SWITCH_COUNT] = {
    [PLAY_PAUSE_AWAY] = { "gameplay",   "PauseOnFocusLoss", true  },
    [PLAY_SKIP_LOGOS] = { "fmv_player", "SkipLogos",        false }
};

static struct {
    bool     on[PLAY_SWITCH_COUNT];
    uint64_t file_seen;
    uint32_t session_asked;
    bool     session_known;
    bool     in_session;
} play;

void play_values_load(void)
{
    uint32_t i;

    for (i = 0; i < (uint32_t)PLAY_SWITCH_COUNT; ++i) {
        play.on[i] = ini_read_bool(SWITCHES[i].section, SWITCHES[i].key, SWITCHES[i].standard);
    }
}

static void ask_for_a_session(uint32_t now_ms)
{
    session_note_t note;

    if (play.session_known && now_ms - play.session_asked < SESSION_ASK_MS) {
        return;
    }
    play.session_known = true;
    play.session_asked = now_ms;
    /* A note that cannot be read leaves the last answer standing: a lost race is no reason to
     * pause a session or to load a save in the middle of one. */
    if (session_note_read(&note)) {
        play.in_session = note.running;
    }
}

void play_values_tick(uint32_t now_ms)
{
    uint64_t written = ini_generation();

    if (written != 0u && written != play.file_seen) {
        play.file_seen = written;
        play_values_load();
    }
    ask_for_a_session(now_ms);
}

bool play_switch_get(play_switch_t which)
{
    return (uint32_t)which < (uint32_t)PLAY_SWITCH_COUNT && play.on[which];
}

bool play_switch_set(play_switch_t which, bool on)
{
    if ((uint32_t)which >= (uint32_t)PLAY_SWITCH_COUNT) {
        return false;
    }
    play.on[which] = on;
    return ini_write_int(SWITCHES[which].section, SWITCHES[which].key, on ? 1 : 0);
}

bool play_in_session(void)
{
    return play.in_session;
}
