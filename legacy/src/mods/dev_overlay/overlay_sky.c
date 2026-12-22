/* overlay_sky.c: see overlay_sky.h. */
#include "overlay_sky.h"

#include "overlay_kit.h"
#include "overlay_row_fill.h"
#include "snow_tuning_row.h"
#include "sky_style_row.h"

#include "common/sky_setting.h"
#include "common/text.h"

static bool variation_standard(float *out)
{
    *out = SKY_VARIATION_STANDARD;
    return true;
}

static bool reach_standard(float *out)
{
    *out = SKY_REACH_STANDARD;
    return true;
}

static void whose_sky(char *out, size_t size)
{
    text_format(out, size, "%s", sky_setting_per_level() ? "This sky is for: this level only"
                                                         : "This sky is for: every level");
}

static bool change_whose_sky(void)
{
    return sky_setting_set_per_level(!sky_setting_per_level());
}

/* Everything under the list. Its slots are the group's own less the list's length. */
static const overlay_kit_entry_t ROWS[] = {
    /* Whole numbers, so the snow's count formatter and its parser, which wants a number ending in a
     * digit, are the right pair. */
    { .type       = OVERLAY_KIT_NUMBER,
      .label      = "Variation (1 to 100)",
      .number     = sky_variation_row_get,
      .set_number = sky_variation_row_set,
      .format     = snow_tuning_format_count,
      .parse      = snow_tuning_parse,
      .minimum    = SKY_VARIATION_LEAST,
      .maximum    = SKY_VARIATION_MOST,
      .step       = 1.0f,
      .coarse     = 10.0f,
      .standard   = variation_standard,
      .offered    = sky_style_row_available },

    /* How far below eye level the sky comes down before the fog takes over. The camera mostly
     * looks down, so a sky that stops at eye level is hardly seen. */
    { .type       = OVERLAY_KIT_NUMBER,
      .label      = "Reach down (0 to 90)",
      .number     = sky_reach_row_get,
      .set_number = sky_reach_row_set,
      .format     = snow_tuning_format_count,
      .parse      = snow_tuning_parse,
      .minimum    = SKY_REACH_LEAST,
      .maximum    = SKY_REACH_MOST,
      .step       = 1.0f,
      .coarse     = 10.0f,
      .standard   = reach_standard,
      .offered    = sky_style_row_available },

    /* Whose sky everything above is. A button and no switch: the folded heading names the chosen
     * sky, and a switch under it would have the heading read ON or OFF instead. */
    { .type       = OVERLAY_KIT_ACTION,
      .label_now  = whose_sky,
      .run        = change_whose_sky,
      .offered    = sky_style_row_available },

    /* Why a choice can seem to do nothing: most of a level's rooms have a ceiling. */
    { .type       = OVERLAY_KIT_NOTE,
      .label      = "    Shows wherever a level is open to",
      .inset      = true },
    { .type       = OVERLAY_KIT_NOTE,
      .label      = "      the sky; indoors nothing changes.",
      .inset      = true }
};

#define ROW_ENTRIES ((uint32_t)(sizeof ROWS / sizeof ROWS[0]))

_Static_assert(OVERLAY_SKY_ROW_COUNT == (uint32_t)SKY_STYLE_ENTRIES + 7u,
               "the list, two numbers of two rows, a button, two notes: the count and the table "
               "have to end together");

static bool is_entry(uint32_t slot)
{
    return slot < OVERLAY_SKY_VARIATION_SLOT;
}

static uint32_t kit_slot(uint32_t slot)
{
    return slot - OVERLAY_SKY_VARIATION_SLOT;
}

uint32_t overlay_sky_row_count(void)
{
    return OVERLAY_SKY_VARIATION_SLOT + overlay_kit_count(ROWS, ROW_ENTRIES);
}

/* One entry of the list, marked when the file names it. Read on every build, so an edit made to
 * the file by hand shows here within the ini reader's own tenth of a second. */
static void entry_row(uint32_t slot, overlay_row_t *out)
{
    overlay_row_defaults(out);
    out->kind      = OVERLAY_ROW_CHOICE;
    out->on        = sky_style_row_get() == (int32_t)slot;
    out->available = sky_style_row_available();
    overlay_row_label(out->label, sky_style_row_name((int32_t)slot));
}

void overlay_sky_row(uint32_t slot, const char *editing_text, overlay_row_t *out)
{
    if (out == NULL) {
        return;
    }
    if (is_entry(slot)) {
        entry_row(slot, out);
        return;
    }
    overlay_kit_fill(ROWS, ROW_ENTRIES, kit_slot(slot), editing_text, out);
}

bool overlay_sky_toggle(uint32_t slot)
{
    if (is_entry(slot)) {
        return sky_style_row_available() && sky_style_row_set((int32_t)slot);
    }
    return overlay_kit_activate(ROWS, ROW_ENTRIES, kit_slot(slot));
}

bool overlay_sky_commit(uint32_t slot, const char *text)
{
    return !is_entry(slot) && overlay_kit_commit(ROWS, ROW_ENTRIES, kit_slot(slot), text);
}

bool overlay_sky_slider_set(uint32_t slot, float fraction)
{
    return !is_entry(slot) && overlay_kit_slider(ROWS, ROW_ENTRIES, kit_slot(slot), fraction);
}

bool overlay_sky_slider_value(uint32_t slot, float fraction, char *out, size_t size)
{
    return !is_entry(slot) &&
           overlay_kit_value_at(ROWS, ROW_ENTRIES, kit_slot(slot), fraction, out, size);
}

bool overlay_sky_slider_limits(uint32_t slot, overlay_number_t *out)
{
    return !is_entry(slot) && overlay_kit_limits(ROWS, ROW_ENTRIES, kit_slot(slot), out);
}
