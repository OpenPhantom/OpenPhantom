/* overlay_note_row.h: the rows that are read and never pressed, and where a row's name starts.
 *
 * A note is a line of text attached to the row above it. A divider is a note without words: a
 * line across the panel with the room of a row round it, between two features of one group.
 */
#ifndef DEV_OVERLAY_OVERLAY_NOTE_ROW_H
#define DEV_OVERLAY_OVERLAY_NOTE_ROW_H

#include "overlay_layout.h"
#include "overlay_model.h"

#include <stddef.h>

/* Where the name of `row`, and the track of a slider row, starts: the column every row shares, or
 * a step further in for a row that belongs to the switch above it. */
float overlay_note_row_name_x(const layout_t *lay, float left, const overlay_row_t *row);

/* Paints a note or a divider at `y`. `scratch` is room for a label cut to fit. */
void overlay_note_row_paint(const layout_t *lay, float left, float right, float y,
                            const overlay_row_t *row, char *scratch, size_t scratch_size);

#endif /* DEV_OVERLAY_OVERLAY_NOTE_ROW_H */
