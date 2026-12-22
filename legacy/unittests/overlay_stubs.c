/* overlay_stubs.c: the drawing and input halves of the overlay, stubbed for the model tests.
 *
 * overlay_model.c, overlay_groups.c and the programs beside them link the real model and the
 * real row sources, and those reach across to the other half of the overlay in a handful of
 * places; the stubs below answer for them, so the programs share one copy instead of each
 * carrying its own. */
#include "overlay_stubs.h"

#include "overlay_draw.h"
#include "overlay_input.h"
#include "spawn_marks.h"

#include <stdbool.h>
#include <stdint.h>

/* The drawing and input halves, stubbed.
 *
 * The sources under test reach across to the other half of the overlay in three places: the size
 * row asks the renderer how big the screen is, the level skip and the free camera both ask the
 * input half to close the panel, and the open-key row hands it a new key. Linking the real
 * overlay_draw.c and overlay_input.c to satisfy those would drag Direct3D and a window procedure
 * into a process that has neither, which is a much larger dependency than the model test wants
 * for two calls it does not exercise.
 *
 * The screen stub answers "no screen", which is the honest answer here and the one the size row is
 * already written to survive: no device means no measurement, so automatic sizing falls back to its
 * own default rather than reading a number out of an uninitialised renderer. */
bool overlay_draw_screen(float *out_width, float *out_height)
{
    (void)out_width;
    (void)out_height;
    return false;
}

/* There is no panel to close, so a close is only counted. The count is what lets a test say that
 * a row which has to close the panel before it acts did ask for the close: the two buttons of the
 * multiplayer group do, and an ask filed under an open panel is read against a player the panel
 * itself holds. */
uint32_t overlay_stubs_closes;

void overlay_input_close(void)
{
    ++overlay_stubs_closes;
}

/* Asked by input_owner.c for who owns the pointer. Nothing in a test process opens the panel. */
bool overlay_input_is_open(void)
{
    return false;
}

/* Reached by the row that binds the key opening the panel. Stubbed rather than linked in, for the
 * same reason the two above are: overlay_input.c installs a window-procedure detour, and a test
 * process has no window. The row's own decisions, which key it refuses and what the chip reads,
 * are the half worth pinning down here and they do not depend on this doing anything. */
void overlay_input_set_key(int32_t virtual_key)
{
    (void)virtual_key;
}

/* Reached by the key rows of the placement mode and of the chat, which refuse the key that opens
 * the panel. With no message hook in a test process no key opens it, so every key is free here. */
bool overlay_input_opens_on(int32_t virtual_key)
{
    (void)virtual_key;
    return false;
}

/* The line across the picture that the quick load speaks through. */
void spawn_marks_banner(const char *text)
{
    (void)text;
}
