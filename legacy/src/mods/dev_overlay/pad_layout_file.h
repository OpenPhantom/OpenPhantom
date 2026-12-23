/* pad_layout_file.h: the PlayStation controller layout in the game's own settings file, obi.ini.
 *
 * The game keeps a pad's bindings under [options], one number per key: X0JOY, Y0JOY, K0JOY and so
 * on, with JOYENABLE as the switch over all of them. This file knows the numbers of the layout the
 * PlayStation release has, tells whether they are the ones in force, writes them, and puts back
 * what the player had before.
 *
 * The player's own bindings are kept in a section of their own in the same obi.ini, so they stay
 * with the file they came from through a reinstall and through a copy of the game to another
 * folder. The keyboard is not touched anywhere here.
 *
 * Every call takes the path, so a test can work on a file of its own.
 */
#ifndef DEV_OVERLAY_PAD_LAYOUT_FILE_H
#define DEV_OVERLAY_PAD_LAYOUT_FILE_H

#include <stdbool.h>
#include <stdint.h>

/* The section the player's own bindings wait in while the PlayStation layout is on. */
#define PAD_LAYOUT_KEPT_SECTION "openphantom_own_pad_layout"

/* Whether the PlayStation layout is the one in the file. Every one of its keys has to carry its
 * number, so a single button bound differently on the controls screen answers false. */
bool pad_layout_file_is_ps1(const char *path);

/* Keeps the player's bindings aside and writes the PlayStation layout. Does nothing, and
 * answers true, when the layout is in the file already, so the bindings kept aside are never
 * replaced by the layout itself. False when the file could not be written. */
bool pad_layout_file_set_ps1(const char *path);

/* Puts the player's own bindings back. With none kept aside, as after an installer that wrote the
 * layout itself, the pad keys are removed and the game uses the layout built into it. False when
 * the file could not be written. */
bool pad_layout_file_set_own(const char *path);

/* JOYENABLE, with the game's own answer of 1 for a file that does not carry it. */
int32_t pad_layout_file_enabled(const char *path);

/* Whether `name` is one of the game's pad bindings: a group letter, a number, JOY. */
bool pad_layout_file_is_binding(const char *name);

/* A binding or JOYENABLE: every key of [options] that belongs to the pad. */
bool pad_layout_file_is_pad_key(const char *name);

#endif /* DEV_OVERLAY_PAD_LAYOUT_FILE_H */
