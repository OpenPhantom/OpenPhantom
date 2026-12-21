/* cut_content.h: the characters and models the game ships and never shows.
 *
 * Every file named here is in the retail archive, has at least one clip, and is placed by none of
 * the eleven retail levels. The program names none of them either, so nothing in the game can bring
 * one out. Several are loaded by a level that never places them, Coruscant alone loads fourteen,
 * which is what an actor cut late in the work leaves behind.
 *
 * A file no level places is not cut for that reason alone. The binoculars, the lizard and the tooth
 * are given by a script and shown on the pause screen, a few pickups are drawn on the weapon screen,
 * and the shots and sparks the program names are drawn by it. Those are used and are not here, and
 * neither are the eighteen files without a clip, which the engine cannot raise (entity_offer.h). Two
 * specks a fiftieth of a unit across, particle.baf and sprkwht.baf, are cut as well and left out,
 * because nobody could see one.
 *
 * Three places read this: the entity spawner's offer, which puts the cut files on shelves of their
 * own; the roster of bodies the player can wear; and the panel's Cut content group. The names a
 * person reads are in entity_names.c with every other.
 *
 * Pure: nothing here reads the engine or the disk. Internal to dev_overlay.
 */
#ifndef DEV_OVERLAY_CUT_CONTENT_H
#define DEV_OVERLAY_CUT_CONTENT_H

#include <stdbool.h>
#include <stdint.h>

typedef enum cut_kind {
    CUT_NONE = 0,      /* not cut content */
    CUT_CHARACTER,     /* a figure, with clips to stand, walk and mostly to talk and die */
    CUT_MODEL          /* a thing: it plays its one clip where it is put */
} cut_kind_t;

typedef struct cut_content_row {
    const char *file;
    cut_kind_t  kind;
    /* Whether the player can wear it. The swap asks a rig for a waist, a chest and a head
     * (character_restmap.c); the four astromechs and Sebulba do not have all three, and a row for
     * one would read n/a from its first press on. */
    bool        wearable;
} cut_content_row_t;

/* How many files there are, and how many of them can be worn. The table checks both. */
#define CUT_CONTENT_ROWS     35u
#define CUT_CONTENT_WEARABLE 20u

/* What `file` is, case aside; CUT_NONE for a file the game uses and for no file at all. */
cut_kind_t cut_content_kind(const char *file);

/* Row `index` of the table, or NULL past its end. */
const cut_content_row_t *cut_content_at(uint32_t index);

/* The file of wearable body `index`, 0 to CUT_CONTENT_WEARABLE - 1, or NULL past the last. */
const char *cut_content_wearable_at(uint32_t index);

#endif /* DEV_OVERLAY_CUT_CONTENT_H */
