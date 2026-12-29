/* original_hold.h: the game's own movement for as long as a key or a pad button is held.
 *
 * Players who like free look and strafe still want the old movement now and then, to back away from
 * something without turning round for one. While the hold is down the game plays as if free look,
 * strafe, the camera follow and the jump steering were all off: left and right turn, back walks
 * backward, the mouse and the right stick turn the player, and the camera sits behind. The settings
 * themselves are not touched and nothing is written to the file.
 *
 * It takes the path the sideways walk and the pad already take in a room with an authored camera
 * (see take_direction_input in input_steer.c), so this is one more reason to go that way and not a
 * second copy of the original's movement. Free look and the follow let go of the camera through the
 * release they use when they are switched off, and pick it up again from where the engine has it,
 * so neither change moves the view by itself.
 *
 * The key and the button are the hold's alone while the scheme is on. The shipped bindings have the
 * side step on the left bumper, and a side step with a direction held is a roll, so the game's own
 * reading of a held bumper would take the turn away. With free look and strafe both off, in a menu
 * and in a conversation the game sees both as before.
 */
#ifndef ENHANCED_INPUT_ORIGINAL_HOLD_H
#define ENHANCED_INPUT_ORIGINAL_HOLD_H

#include <stdbool.h>
#include <stdint.h>

/* Reads the two settings, places the frame callback and the detour on the game's button reader.
 * After free look and the switches, whose answers it asks every frame. */
void original_hold_install(void);

/* Reads the two settings again. The once-a-second switch poll calls it. */
void original_hold_refresh(void);

/* True while the hold is down. Changes only at the end of a drawn frame, so every substep and the
 * camera update of one frame get the same answer. */
bool original_hold_is_down(void);

#endif /* ENHANCED_INPUT_ORIGINAL_HOLD_H */
