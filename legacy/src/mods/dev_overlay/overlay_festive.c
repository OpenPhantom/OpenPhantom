/* overlay_festive.c: see overlay_festive.h. */
#include "overlay_festive.h"

#include "candy_canes_row.h"
#include "festive_switches.h"
#include "hats_row.h"
#include "hats_tuning_row.h"
#include "overlay_kit.h"
#include "sleighs_row.h"
#include "snow_row.h"
#include "snow_tuning_row.h"
#include "snowballs_row.h"

/* The drawn slots, in order. session_lock.c holds none of them in a session, so none is named
 * there. A NUMBER entry in the table below is two of these. */
typedef enum festive_slot {
    FESTIVE_ALL = 0,
    FESTIVE_ALL_DIVIDER,
    FESTIVE_SNOW,
    FESTIVE_FLAKES,
    FESTIVE_FLAKES_TRACK,
    FESTIVE_FLAKE_SIZE,
    FESTIVE_FLAKE_SIZE_TRACK,
    FESTIVE_FALL_SPEED,
    FESTIVE_FALL_SPEED_TRACK,
    FESTIVE_FLOOR_COVER,
    FESTIVE_FLOOR_COVER_TRACK,
    FESTIVE_RESET,
    FESTIVE_FOOTPRINTS,
    FESTIVE_FOOTPRINTS_NOTE,
    FESTIVE_FOOTPRINTS_NOTE_MORE,
    FESTIVE_SETTLE,
    FESTIVE_HATS_DIVIDER,
    FESTIVE_HATS,
    FESTIVE_HAT_SIZE,
    FESTIVE_HAT_SIZE_TRACK,
    FESTIVE_HAT_FOLD,
    FESTIVE_HAT_FOLD_TRACK,
    FESTIVE_HAT_FLOP,
    FESTIVE_HAT_FLOP_TRACK,
    FESTIVE_BOBBLE_SIZE,
    FESTIVE_BOBBLE_SIZE_TRACK,
    FESTIVE_HATS_RESET,
    FESTIVE_SNOWBALLS_DIVIDER,
    FESTIVE_SNOWBALLS,
    FESTIVE_SNOWBALLS_NOTE,
    FESTIVE_SNOWBALLS_NOTE_MORE,
    FESTIVE_SNOWBALLS_NOTE_LAST,
    FESTIVE_CANES_DIVIDER,
    FESTIVE_CANES,
    FESTIVE_CANES_STRAIGHT,
    FESTIVE_CANES_OWN,
    FESTIVE_CANES_STRIPES,
    FESTIVE_CANES_STRIPES_TRACK,
    FESTIVE_CANES_THICKNESS,
    FESTIVE_CANES_THICKNESS_TRACK,
    FESTIVE_CANES_RESET,
    FESTIVE_CANES_NOTE,
    FESTIVE_CANES_NOTE_MORE,
    FESTIVE_LAST_DIVIDER,
    FESTIVE_PRESENTS,
    FESTIVE_BOLTS,
    FESTIVE_BELLS,
    FESTIVE_SNOWMEN,
    FESTIVE_LAST_NOTE,
    FESTIVE_LAST_NOTE_MORE,
    FESTIVE_SLEIGHS_DIVIDER,
    FESTIVE_SLEIGHS,
    FESTIVE_RIDE,
    FESTIVE_RIDE_SPEED,
    FESTIVE_RIDE_SPEED_TRACK,
    FESTIVE_RIDE_FLIP,
    FESTIVE_RIDE_NOTE,
    FESTIVE_RIDE_NOTE_OUT,
    FESTIVE_RIDE_NOTE_STEER,
    FESTIVE_RIDE_NOTE_GO,
    FESTIVE_RIDE_NOTE_STOP,
    FESTIVE_RIDE_NOTE_ALONE
} festive_slot_t;

_Static_assert((uint32_t)FESTIVE_RIDE_NOTE_ALONE + 1u == OVERLAY_FESTIVE_ROW_COUNT,
               "the slot enum and OVERLAY_FESTIVE_ROW_COUNT have to end together, or the last "
               "row is either built and never drawn or drawn and never built");

/* What Default puts back on each track: the number snow_mode.dll runs at with the key absent. */
static bool flakes_standard(float *out)
{
    *out = SNOW_FLAKES_STANDARD;
    return true;
}

static bool flake_size_standard(float *out)
{
    *out = SNOW_FLAKE_SIZE_STANDARD;
    return true;
}

static bool fall_speed_standard(float *out)
{
    *out = SNOW_FALL_SPEED_STANDARD;
    return true;
}

static bool floor_cover_standard(float *out)
{
    *out = SNOW_FLOOR_COVER_STANDARD;
    return true;
}

/* And what it puts back on each of the hat's tracks: the number santa_hats.dll runs at with the
 * key absent: the hat as it was first played. */
static bool hat_size_standard(float *out)
{
    *out = HATS_SIZE_STANDARD;
    return true;
}

static bool hat_fold_standard(float *out)
{
    *out = HATS_FOLD_STANDARD;
    return true;
}

static bool hat_flop_standard(float *out)
{
    *out = HATS_FLOP_STANDARD;
    return true;
}

static bool bobble_size_standard(float *out)
{
    *out = HATS_BOBBLE_STANDARD;
    return true;
}

/* And on the cane's two. */
static bool stripes_standard(float *out)
{
    *out = CANES_STRIPES_STANDARD;
    return true;
}

static bool thickness_standard(float *out)
{
    *out = CANES_THICKNESS_STANDARD;
    return true;
}

/* And on the sleigh's. */
static bool sleigh_speed_standard(float *out)
{
    *out = SLEIGH_SPEED_STANDARD;
    return true;
}

/* Every row is offered only while the DLL that reads its key is loaded. A player without one sees
 * why nothing changes. None has a host value: each player turns them on for their own screen, in a
 * session too.
 *
 * The button, four features with settings of their own, four without and the sleighs, with lines
 * between them.
 * Each feature starts with its switch at the edge, and all that belongs to that switch is set
 * further in, so a slider reads as the switch's above it. */
static const overlay_kit_entry_t ROWS[] = {
    /* A button and not a switch: it has no state of its own, and a folded heading counts the
     * switches that are on. */
    { .type       = OVERLAY_KIT_ACTION,
      .label_now  = festive_all_label,
      .run        = festive_all_run,
      .offered    = festive_all_offered },

    { .type       = OVERLAY_KIT_DIVIDER },

    { .type       = OVERLAY_KIT_TOGGLE,
      .label      = "Snow",
      .get_on     = snow_row_get,
      .set_on     = snow_row_set,
      .offered    = snow_row_available },

    { .type       = OVERLAY_KIT_NUMBER,
      .label      = "Flakes (0 to 2000)",
      .inset      = true,
      .number     = snow_flakes_row_get,
      .set_number = snow_flakes_row_set,
      .format     = snow_tuning_format_count,
      .parse      = snow_tuning_parse,
      .minimum    = SNOW_FLAKES_LEAST,
      .maximum    = SNOW_FLAKES_MOST,
      .step       = 10.0f,
      .coarse     = 100.0f,
      .standard   = flakes_standard,
      .offered    = snow_row_available },

    { .type       = OVERLAY_KIT_NUMBER,
      .label      = "Flake size (0.5 to 3)",
      .inset      = true,
      .number     = snow_flake_size_row_get,
      .set_number = snow_flake_size_row_set,
      .format     = snow_tuning_format_scale,
      .parse      = snow_tuning_parse,
      .minimum    = SNOW_FLAKE_SIZE_LEAST,
      .maximum    = SNOW_FLAKE_SIZE_MOST,
      .step       = 0.05f,
      .coarse     = 0.25f,
      .standard   = flake_size_standard,
      .offered    = snow_row_available },

    /* Gentle snow at the low end, a blizzard at the high one: it scales the time the flakes
     * step by, so the fall and the drift change together. */
    { .type       = OVERLAY_KIT_NUMBER,
      .label      = "Fall speed (0.25 to 3)",
      .inset      = true,
      .number     = snow_fall_speed_row_get,
      .set_number = snow_fall_speed_row_set,
      .format     = snow_tuning_format_scale,
      .parse      = snow_tuning_parse,
      .minimum    = SNOW_FALL_SPEED_LEAST,
      .maximum    = SNOW_FALL_SPEED_MOST,
      .step       = 0.05f,
      .coarse     = 0.25f,
      .standard   = fall_speed_standard,
      .offered    = snow_row_available },

    { .type       = OVERLAY_KIT_NUMBER,
      .label      = "Floor snow (0 to 1)",
      .inset      = true,
      .number     = snow_floor_cover_row_get,
      .set_number = snow_floor_cover_row_set,
      .format     = snow_tuning_format_scale,
      .parse      = snow_tuning_parse,
      .minimum    = SNOW_FLOOR_COVER_LEAST,
      .maximum    = SNOW_FLOOR_COVER_MOST,
      .step       = 0.01f,
      .coarse     = 0.1f,
      .standard   = floor_cover_standard,
      .offered    = snow_row_available },

    /* Directly under the four numbers it puts back, so it reads as theirs. The label says
     * numbers because no switch is touched: Snow, the two below and the hats stay as set. */
    { .type       = OVERLAY_KIT_ACTION,
      .label      = "Reset snow numbers to defaults",
      .inset      = true,
      .run        = snow_tuning_reset,
      .offered    = snow_row_available },

    /* Two switches that ride on the snow and do nothing while it is off. */
    { .type       = OVERLAY_KIT_TOGGLE,
      .label      = "Footprints in the snow",
      .inset      = true,
      .get_on     = snow_row_footprints_get,
      .set_on     = snow_row_footprints_set,
      .offered    = snow_row_available },

    /* Why the switch can be on and the ground still bare of prints, as two indented lines
     * the way the free camera's notes are written: one would not fit a row. */
    { .type       = OVERLAY_KIT_NOTE,
      .label      = "    Footprints appear once the snow",
      .inset      = true },
    { .type       = OVERLAY_KIT_NOTE,
      .label      = "      on the ground is thick enough.",
      .inset      = true },

    { .type       = OVERLAY_KIT_TOGGLE,
      .label      = "Snow settles",
      .inset      = true,
      .get_on     = snow_row_settle_get,
      .set_on     = snow_row_settle_set,
      .offered    = snow_row_available },

    { .type       = OVERLAY_KIT_DIVIDER },

    /* After the snow's rows, since it is a DLL of its own and does not need the snow on. */
    { .type       = OVERLAY_KIT_TOGGLE,
      .label      = "Santa hats",
      .get_on     = hats_row_get,
      .set_on     = hats_row_set,
      .offered    = hats_row_available },

    /* The hat's four numbers directly under its switch, as the snow's are under Snow. Every hat
     * is built again within a second of a change. */
    { .type       = OVERLAY_KIT_NUMBER,
      .label      = "Hat size (0.5 to 2)",
      .inset      = true,
      .number     = hats_size_row_get,
      .set_number = hats_size_row_set,
      .format     = snow_tuning_format_scale,
      .parse      = snow_tuning_parse,
      .minimum    = HATS_SIZE_LEAST,
      .maximum    = HATS_SIZE_MOST,
      .step       = 0.05f,
      .coarse     = 0.25f,
      .standard   = hat_size_standard,
      .offered    = hats_row_available },

    /* Degrees the tube turns over: 0 is an upright cone, 180 hangs straight down. */
    { .type       = OVERLAY_KIT_NUMBER,
      .label      = "Hat fold (0 to 180)",
      .inset      = true,
      .number     = hats_fold_row_get,
      .set_number = hats_fold_row_set,
      .format     = snow_tuning_format_count,
      .parse      = snow_tuning_parse,
      .minimum    = HATS_FOLD_LEAST,
      .maximum    = HATS_FOLD_MOST,
      .step       = 1.0f,
      .coarse     = 10.0f,
      .standard   = hat_fold_standard,
      .offered    = hats_row_available },

    /* How far the tube runs on past the fold: 0 ends it at the fold, 1 runs twice the standard. */
    { .type       = OVERLAY_KIT_NUMBER,
      .label      = "Hat flop (0 to 1)",
      .inset      = true,
      .number     = hats_flop_row_get,
      .set_number = hats_flop_row_set,
      .format     = snow_tuning_format_scale,
      .parse      = snow_tuning_parse,
      .minimum    = HATS_FLOP_LEAST,
      .maximum    = HATS_FLOP_MOST,
      .step       = 0.01f,
      .coarse     = 0.1f,
      .standard   = hat_flop_standard,
      .offered    = hats_row_available },

    { .type       = OVERLAY_KIT_NUMBER,
      .label      = "Bobble size (0.1 to 0.6)",
      .inset      = true,
      .number     = hats_bobble_row_get,
      .set_number = hats_bobble_row_set,
      .format     = snow_tuning_format_scale,
      .parse      = snow_tuning_parse,
      .minimum    = HATS_BOBBLE_LEAST,
      .maximum    = HATS_BOBBLE_MOST,
      .step       = 0.01f,
      .coarse     = 0.05f,
      .standard   = bobble_size_standard,
      .offered    = hats_row_available },

    /* Under the four numbers it puts back; the Santa hats switch stays as set. */
    { .type       = OVERLAY_KIT_ACTION,
      .label      = "Reset hat to defaults",
      .inset      = true,
      .run        = hats_tuning_reset,
      .offered    = hats_row_available },

    { .type       = OVERLAY_KIT_DIVIDER },

    /* A DLL of its own that needs neither the snow nor the hats. */
    { .type       = OVERLAY_KIT_TOGGLE,
      .label      = "Snowball grenades",
      .get_on     = snowballs_row_get,
      .set_on     = snowballs_row_set,
      .offered    = snowballs_row_available },

    /* A friend in a session with the switch off is hit by what looks like a grenade to them, so
     * the menu says whose picture it is and that a snowball is no softer. */
    { .type       = OVERLAY_KIT_NOTE,
      .label      = "    In multiplayer each player turns",
      .inset      = true },
    { .type       = OVERLAY_KIT_NOTE,
      .label      = "      this on to see it. Snowballs",
      .inset      = true },
    { .type       = OVERLAY_KIT_NOTE,
      .label      = "      hurt as much as grenades do.",
      .inset      = true },

    { .type       = OVERLAY_KIT_DIVIDER },

    /* The lightsabers, again a DLL that needs none of the others. */
    { .type       = OVERLAY_KIT_TOGGLE,
      .label      = "Candy cane lightsabers",
      .get_on     = candy_canes_row_get,
      .set_on     = candy_canes_row_set,
      .offered    = candy_canes_row_available },

    { .type       = OVERLAY_KIT_TOGGLE,
      .label      = "Straight end",
      .inset      = true,
      .get_on     = candy_canes_straight_get,
      .set_on     = candy_canes_straight_set,
      .offered    = candy_canes_row_available },

    /* Blue stripes for Obi-Wan and green for Qui-Gon. Off, every cane has red ones. */
    { .type       = OVERLAY_KIT_TOGGLE,
      .label      = "Blade's own colour",
      .inset      = true,
      .get_on     = candy_canes_own_get,
      .set_on     = candy_canes_own_set,
      .offered    = candy_canes_row_available },

    { .type       = OVERLAY_KIT_NUMBER,
      .label      = "Stripes (4 to 14)",
      .inset      = true,
      .number     = candy_canes_stripes_get,
      .set_number = candy_canes_stripes_set,
      .format     = snow_tuning_format_count,
      .parse      = snow_tuning_parse,
      .minimum    = CANES_STRIPES_LEAST,
      .maximum    = CANES_STRIPES_MOST,
      .step       = 1.0f,
      .coarse     = 2.0f,
      .standard   = stripes_standard,
      .offered    = candy_canes_row_available },

    { .type       = OVERLAY_KIT_NUMBER,
      .label      = "Thickness (0.5 to 2)",
      .inset      = true,
      .number     = candy_canes_thickness_get,
      .set_number = candy_canes_thickness_set,
      .format     = snow_tuning_format_scale,
      .parse      = snow_tuning_parse,
      .minimum    = CANES_THICKNESS_LEAST,
      .maximum    = CANES_THICKNESS_MOST,
      .step       = 0.05f,
      .coarse     = 0.25f,
      .standard   = thickness_standard,
      .offered    = candy_canes_row_available },

    /* Puts back the two switches and the two numbers over it; the canes stay on. */
    { .type       = OVERLAY_KIT_ACTION,
      .label      = "Reset candy canes to defaults",
      .inset      = true,
      .run        = candy_canes_reset,
      .offered    = candy_canes_row_available },

    { .type       = OVERLAY_KIT_NOTE,
      .label      = "    In multiplayer each player turns",
      .inset      = true },
    { .type       = OVERLAY_KIT_NOTE,
      .label      = "      this on to see it.",
      .inset      = true },

    { .type       = OVERLAY_KIT_DIVIDER },

    /* Four DLLs with nothing to set, so they stand together. */
    { .type       = OVERLAY_KIT_TOGGLE,
      .label      = "Presents for pickups",
      .get_on     = presents_row_get,
      .set_on     = presents_row_set,
      .offered    = presents_row_available },
    { .type       = OVERLAY_KIT_TOGGLE,
      .label      = "Red and green blaster bolts",
      .get_on     = holiday_bolts_row_get,
      .set_on     = holiday_bolts_row_set,
      .offered    = holiday_bolts_row_available },
    { .type       = OVERLAY_KIT_TOGGLE,
      .label      = "Jingle bells",
      .get_on     = jingle_bells_row_get,
      .set_on     = jingle_bells_row_set,
      .offered    = jingle_bells_row_available },
    { .type       = OVERLAY_KIT_TOGGLE,
      .label      = "Snowmen",
      .get_on     = snowmen_row_get,
      .set_on     = snowmen_row_set,
      .offered    = snowmen_row_available },

    { .type       = OVERLAY_KIT_NOTE,
      .label      = "    In multiplayer each player turns",
      .inset      = true },
    { .type       = OVERLAY_KIT_NOTE,
      .label      = "      these on to see or hear them.",
      .inset      = true },

    { .type       = OVERLAY_KIT_DIVIDER },

    /* One DLL with two switches that need nothing of each other. */
    { .type       = OVERLAY_KIT_TOGGLE,
      .label      = "Vehicles as Santa sleighs",
      .get_on     = sleighs_vehicles_get,
      .set_on     = sleighs_vehicles_set,
      .offered    = sleighs_row_available },
    { .type       = OVERLAY_KIT_TOGGLE,
      .label_now  = sleighs_ride_label,
      .get_on     = sleighs_ride_get,
      .set_on     = sleighs_ride_set,
      .offered    = sleighs_row_available },

    /* Times a run. */
    { .type       = OVERLAY_KIT_NUMBER,
      .label      = "Sleigh speed (1 to 3)",
      .inset      = true,
      .number     = sleighs_speed_get,
      .set_number = sleighs_speed_set,
      .format     = snow_tuning_format_scale,
      .parse      = snow_tuning_parse,
      .minimum    = SLEIGH_SPEED_LEAST,
      .maximum    = SLEIGH_SPEED_MOST,
      .step       = 0.05f,
      .coarse     = 0.25f,
      .standard   = sleigh_speed_standard,
      .offered    = sleighs_row_available },

    /* Off, pushing the stick away dives. */
    { .type       = OVERLAY_KIT_TOGGLE,
      .label      = "Stick forward climbs",
      .inset      = true,
      .get_on     = sleighs_flip_get,
      .set_on     = sleighs_flip_set,
      .offered    = sleighs_row_available },

    { .type       = OVERLAY_KIT_NOTE,
      .label      = "    Press either beside it to get in,",
      .inset      = true },
    { .type       = OVERLAY_KIT_NOTE,
      .label      = "      and again to land and get out.",
      .inset      = true },
    { .type       = OVERLAY_KIT_NOTE,
      .label      = "    Left stick or walking keys steer.",
      .inset      = true },
    { .type       = OVERLAY_KIT_NOTE,
      .label      = "    Right trigger or Run goes faster,",
      .inset      = true },
    { .type       = OVERLAY_KIT_NOTE,
      .label      = "      left trigger or Jump stops.",
      .inset      = true },
    { .type       = OVERLAY_KIT_NOTE,
      .label      = "    Single player only.",
      .inset      = true }
};

#define ROW_ENTRIES ((uint32_t)(sizeof ROWS / sizeof ROWS[0]))

uint32_t overlay_festive_row_count(void)
{
    return overlay_kit_count(ROWS, ROW_ENTRIES);
}

void overlay_festive_row(uint32_t slot, const char *editing_text, overlay_row_t *out)
{
    overlay_kit_fill(ROWS, ROW_ENTRIES, slot, editing_text, out);
}

bool overlay_festive_toggle(uint32_t slot)
{
    return overlay_kit_activate(ROWS, ROW_ENTRIES, slot);
}

bool overlay_festive_commit(uint32_t slot, const char *text)
{
    return overlay_kit_commit(ROWS, ROW_ENTRIES, slot, text);
}

bool overlay_festive_slider_set(uint32_t slot, float fraction)
{
    return overlay_kit_slider(ROWS, ROW_ENTRIES, slot, fraction);
}

bool overlay_festive_slider_value(uint32_t slot, float fraction, char *out, size_t size)
{
    return overlay_kit_value_at(ROWS, ROW_ENTRIES, slot, fraction, out, size);
}

bool overlay_festive_slider_limits(uint32_t slot, overlay_number_t *out)
{
    return overlay_kit_limits(ROWS, ROW_ENTRIES, slot, out);
}
