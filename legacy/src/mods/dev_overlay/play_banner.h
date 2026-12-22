/* play_banner.h: one line at the top of the picture for a few seconds, with the panel closed.
 *
 * For what the quick load's key could not do. The placement mode's own line has the place while
 * that mode runs.
 */
#ifndef DEV_OVERLAY_PLAY_BANNER_H
#define DEV_OVERLAY_PLAY_BANNER_H

#include <stdint.h>

#define PLAY_BANNER_MAX 96u

/* Puts `text` up for `for_ms`, in place of whatever stood. NULL or an empty text takes it down. */
void play_banner_say(const char *text, uint32_t for_ms);

/* The standing text, or NULL when none stands at `now_ms`. */
const char *play_banner_text(uint32_t now_ms);

/* Once a frame, where the picture is still open: draws it. */
void play_banner_draw(uint32_t now_ms);

#endif /* DEV_OVERLAY_PLAY_BANNER_H */
