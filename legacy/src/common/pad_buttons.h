/* pad_buttons.h: the buttons of a controller by name, as the settings file writes them.
 *
 * The bits are XInput's own, so a reader of the pad needs no XInput header to test one.
 */
#ifndef OPENPHANTOM_PAD_BUTTONS_H
#define OPENPHANTOM_PAD_BUTTONS_H

#include <stdint.h>

#define PAD_BUTTON_DPAD_UP        0x0001u
#define PAD_BUTTON_DPAD_DOWN      0x0002u
#define PAD_BUTTON_DPAD_LEFT      0x0004u
#define PAD_BUTTON_DPAD_RIGHT     0x0008u
#define PAD_BUTTON_START          0x0010u
#define PAD_BUTTON_BACK           0x0020u   /* View on an Xbox One pad, Back on a 360 pad */
#define PAD_BUTTON_LEFT_THUMB     0x0040u   /* the sticks pressed in */
#define PAD_BUTTON_RIGHT_THUMB    0x0080u
#define PAD_BUTTON_LEFT_SHOULDER  0x0100u
#define PAD_BUTTON_RIGHT_SHOULDER 0x0200u
#define PAD_BUTTON_A              0x1000u
#define PAD_BUTTON_B              0x2000u
#define PAD_BUTTON_X              0x4000u
#define PAD_BUTTON_Y              0x8000u

/* The button bits a setting's words name, "LS RS", "View", "LB+RB", case aside. A word that names
 * none is dropped. Names: A B X Y LB RB LS RS View Menu Back Start Up Down Left Right. */
uint32_t pad_buttons_named(const char *words);

#endif /* OPENPHANTOM_PAD_BUTTONS_H */
