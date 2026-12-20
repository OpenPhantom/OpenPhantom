/* festive_switches.h: the four Festive features that are one switch each, and the button that turns
 * every feature of the group on or off.
 *
 * The four are presents, holiday bolts, jingle bells and snowmen. Each reads and writes one key of
 * the DLL of that name and never calls the DLL, which re-reads its key about once a second. Each is
 * offered only while its DLL is loaded.
 *
 * The button covers the switch of every feature and the footprints. It leaves `Snow settles` as it
 * is, and every switch and number that only changes how a feature looks. A feature whose DLL is not
 * loaded is left out of it.
 */
#ifndef DEV_OVERLAY_FESTIVE_SWITCHES_H
#define DEV_OVERLAY_FESTIVE_SWITCHES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool presents_row_get(void);
bool presents_row_set(bool enabled);
bool presents_row_available(void);

bool holiday_bolts_row_get(void);
bool holiday_bolts_row_set(bool enabled);
bool holiday_bolts_row_available(void);

bool jingle_bells_row_get(void);
bool jingle_bells_row_set(bool enabled);
bool jingle_bells_row_available(void);

bool snowmen_row_get(void);
bool snowmen_row_set(bool enabled);
bool snowmen_row_available(void);

/* One switch the button covers. */
typedef struct festive_switch {
    bool (*get)(void);
    bool (*set)(bool enabled);
    bool (*available)(void);
} festive_switch_t;

/* The switches the group's button covers. */
const festive_switch_t *festive_switches(uint32_t *count);

/* Over any such list: whether one of them can be used, whether each that can is on, and the press.
 * A press turns them all on, or all off when each is on already. It answers false when a write did
 * not land; the others are still attempted. */
bool festive_any_offered(const festive_switch_t *list, uint32_t count);
bool festive_all_on(const festive_switch_t *list, uint32_t count);
bool festive_press(const festive_switch_t *list, uint32_t count);

/* The button's row: what it says, which is what the next press does, whether it is offered, and
 * the press. */
void festive_all_label(char *out, size_t size);
bool festive_all_offered(void);
bool festive_all_run(void);

#endif /* DEV_OVERLAY_FESTIVE_SWITCHES_H */
