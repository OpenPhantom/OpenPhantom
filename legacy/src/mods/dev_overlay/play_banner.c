/* play_banner.c: see play_banner.h. */
#include "play_banner.h"

#include "spawn_marks.h"

#include "common/text.h"

#include <windows.h>

static struct {
    char     text[PLAY_BANNER_MAX];
    uint32_t since;
    uint32_t for_ms;
} banner;

void play_banner_say(const char *text, uint32_t for_ms)
{
    text_format(banner.text, sizeof banner.text, "%s", text != NULL ? text : "");
    banner.since  = (uint32_t)GetTickCount();
    banner.for_ms = for_ms;
}

const char *play_banner_text(uint32_t now_ms)
{
    if (banner.text[0] != '\0' && now_ms - banner.since >= banner.for_ms) {
        banner.text[0] = '\0';
    }
    return banner.text[0] != '\0' ? banner.text : NULL;
}

void play_banner_draw(uint32_t now_ms)
{
    const char *text = play_banner_text(now_ms);

    if (text != NULL) {
        spawn_marks_banner(text);
    }
}
