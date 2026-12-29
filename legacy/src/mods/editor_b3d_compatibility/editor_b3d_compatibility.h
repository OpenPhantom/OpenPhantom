/* editor_b3d_compatibility.h: what a level built in the editor can carry that the engine cannot.
 *
 * The editor writes a level the 1999 engine loads, and some of what an author can build there has
 * no path through that engine at all. A sky is the first: the engine has none, and what stands
 * behind a level is the frame buffer cleared to the fog colour the author wrote into the world
 * header. This module reads what the editor appended to the level file and draws it.
 *
 * The game's own levels carry nothing of the editor's, so they look as they always did until a
 * sky is picked in the developer panel. A picked sky is drawn over one the level carries. The two
 * redirects, on the level load and on the world pass, are written at start and stay; Enabled=0
 * leaves both out.
 */
#ifndef EDITOR_B3D_COMPATIBILITY_H
#define EDITOR_B3D_COMPATIBILITY_H

/* Resolves the sites and watches the level load. Says in the log what it did; a refusal anywhere
 * leaves the engine untouched and every level draws as it always did. */
void editor_b3d_compatibility_install(void);

#endif /* EDITOR_B3D_COMPATIBILITY_H */
