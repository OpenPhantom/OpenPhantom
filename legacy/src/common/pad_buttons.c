/* pad_buttons.c: see pad_buttons.h. */
#include "pad_buttons.h"

#include <stddef.h>
#include <string.h>

uint32_t pad_buttons_named(const char *words)
{
    static const struct {
        const char *name;
        uint32_t    bit;
    } NAMES[] = {
        { "A", PAD_BUTTON_A }, { "B", PAD_BUTTON_B }, { "X", PAD_BUTTON_X }, { "Y", PAD_BUTTON_Y },
        { "LB", PAD_BUTTON_LEFT_SHOULDER }, { "RB", PAD_BUTTON_RIGHT_SHOULDER },
        { "LS", PAD_BUTTON_LEFT_THUMB }, { "RS", PAD_BUTTON_RIGHT_THUMB },
        { "View", PAD_BUTTON_BACK }, { "Back", PAD_BUTTON_BACK },
        { "Menu", PAD_BUTTON_START }, { "Start", PAD_BUTTON_START },
        { "Up", PAD_BUTTON_DPAD_UP }, { "Down", PAD_BUTTON_DPAD_DOWN },
        { "Left", PAD_BUTTON_DPAD_LEFT }, { "Right", PAD_BUTTON_DPAD_RIGHT }
    };
    uint32_t bits = 0;
    const char *at = words;

    while (at != NULL && *at != '\0') {
        char     word[16];
        uint32_t n = 0;
        uint32_t i;

        while (*at == ' ' || *at == ',' || *at == '+') {
            at++;
        }
        while (*at != '\0' && *at != ' ' && *at != ',' && *at != '+' && n + 1u < sizeof word) {
            word[n++] = *at++;
        }
        word[n] = '\0';
        if (n == 0) {
            break;
        }
        for (i = 0; i < sizeof NAMES / sizeof NAMES[0]; ++i) {
            if (_stricmp(word, NAMES[i].name) == 0) {
                bits |= NAMES[i].bit;
            }
        }
    }
    return bits;
}
