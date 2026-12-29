/* loading_picture.h: the loading picture between two levels reaches the screen. */
#ifndef LOADING_PICTURE_H
#define LOADING_PICTURE_H

/* Reads its own key, [render_guard] ShowLoadingPicture, and stays off with a line in the log when
 * the loading screen or the fade cannot be found. */
void loading_picture_install(void);

#endif /* LOADING_PICTURE_H */
