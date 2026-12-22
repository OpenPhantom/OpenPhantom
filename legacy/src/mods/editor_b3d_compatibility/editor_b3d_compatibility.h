/* editor_b3d_compatibility.h: what a level built in the editor can carry that the engine cannot.
 *
 * The editor writes a level the 1999 engine loads, and some of what an author can build there has
 * no path through that engine at all. A sky is the first: the engine has none, and what stands
 * behind a level is the frame buffer cleared to the fog colour the author wrote into the world
 * header. This module reads what the editor appended to the level file and draws it.
 *
 * A player of the unmodified game sees nothing, meant literally. The game's own levels carry
 * nothing of the editor's, so no level asks this module to draw, no redirect is ever written into
 * the engine, and the game runs as though the file were not in the folder. A level
 * that does carry something has been built by somebody, out of their own copy of the game, in the
 * editor. There is no setting for any of it: a level either carries a sky or it does not.
 */
#ifndef EDITOR_B3D_COMPATIBILITY_H
#define EDITOR_B3D_COMPATIBILITY_H

/* Resolves the sites and watches the level load. Says in the log what it did; a refusal anywhere
 * leaves the engine untouched and every level draws as it always did. */
void editor_b3d_compatibility_install(void);

#endif /* EDITOR_B3D_COMPATIBILITY_H */
