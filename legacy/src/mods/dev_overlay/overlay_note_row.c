/* overlay_note_row.c: see overlay_note_row.h. */
#include "overlay_note_row.h"

#include "overlay_draw.h"
#include "overlay_look.h"

#define NAME_X 2.25f      /* text heights from the panel's left edge */

float overlay_note_row_name_x(const layout_t *lay, float left, const overlay_row_t *row)
{
    return left + (NAME_X + (row->inset ? OVERLAY_INSET : 0.0f)) * lay->text_h;
}

void overlay_note_row_paint(const layout_t *lay, float left, float right, float y,
                            const overlay_row_t *row, char *scratch, size_t scratch_size)
{
    /* Full row width, no chip and no hover fill, because it is a note attached to the row
     * above it, not a control of its own, and dimmed the same way an unavailable row's
     * name is so it reads as secondary at a glance and not as another cheat to look for. */
    const float name_x = overlay_note_row_name_x(lay, left, row);
    const float edge = right - OVERLAY_EDGE_PAD * lay->text_h;

    if (row->divider) {
        const float mid = y + lay->row_h * 0.5f;

        overlay_draw_fill(name_x, mid - lay->rule * 0.5f, edge, mid + lay->rule * 0.5f, C_RULE);
        return;
    }
    /* A refusal is the one note that is not secondary: it is the answer to something the player
     * just tried. Every other note stays the dim grey it has always been. */
    overlay_draw_write_in(overlay_draw_fit(row->label, edge - name_x, scratch, scratch_size),
                          name_x, y, lay->row_h, row->warn ? C_WARN : C_ROW_TEXT_DIM);
}
