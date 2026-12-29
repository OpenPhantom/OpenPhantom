/* trade_pickup.c: the blaster a trader gives for the krayt dragon tooth can be collected.
 *
 * ============================== What is actually broken =======================================
 *
 * Field report: in Mos Espa, trading the tooth sometimes gives no ammunition. There is no ammo
 * limit behind it; the engine adds a pickup's rounds to the count without a cap.
 *
 * The trader's script answers the accepted trade with opcode 0x60F, which spawns a placement
 * linked to the trader, and then clears the tooth's story flag whatever came of it. The placement
 * is an ordinary blaster pickup lying 0.65 to 0.7 units from the trader. The opcode's second
 * argument replaces the placement's script, and here it names the script of the podracer parts:
 * once the player is within 0.3 units it plays a sound and removes the item, because a part is
 * collected by a story flag and not by touch.
 *
 * A blaster is collected by touch, and touch is nearer than that. The hero's cylinder has a radius
 * of 0.15 and the pickup's 0.05, so they meet at 0.2. The script sees 0.3 in one step and removes
 * the item in the next, so the player has to cover the tenth between them in a single step of a
 * 32nd of a second. Walking covers 0.0625 and never does it; running covers 0.109 and does it
 * about one time in ten. A player who already stands on the spot when the trade is accepted
 * touches the item before its script has run once, and is paid.
 *
 * Both traders in Mos Espa do this. The trader in the level of the first duel hands out one of
 * Qui-Gon's own scene scripts instead, by the same mistake.
 *
 * ============================== What this does ================================================
 *
 * The one call opcode 0x60F makes to the spawner is redirected through a stub that corrects the
 * script argument and jumps on. A pickup, by class, that has a script of its own is spawned with
 * it, which is what the activation scan does for every pickup lying in a level. Over the eleven
 * levels that changes the three traders, and one thermal detonator in the race level whose two
 * scripts are the same empty one.
 *
 * The stub jumps and does not call, so the spawner still sees the engine's own return address:
 * the multiplayer module tells the engine's spawns from its own by it.
 */
#include "trade_pickup.h"

#include "trade_pickup_rule.h"

#include "common/ini.h"
#include "common/logging.h"
#include "common/memory.h"
#include "common/patch.h"
#include "common/signature.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* --- opcode 0x60F's arm in ai_run, 0x0043513A in retail ----------------------------------------
 * The placement index out of the trader's link table, the record out of the level's table, the
 * three arguments and the call at 0x0043516D. The pattern ends at the stack adjust because one
 * known build has nothing in common with retail behind it. */
static const uint8_t SIG_SCRIPT_SPAWN[] = {
    0x33, 0xC9, 0x66, 0x8B, 0x4C, 0x42, 0x6C,           /* movzx ecx,[eax+link*2+0x6C]         */
    0x89, 0x4D, 0x88,                                   /* mov [ebp-0x78],ecx     the index    */
    0x8B, 0x15, 0x00, 0x00, 0x00, 0x00,                 /* mov edx,[g_level]                   */
    0x8B, 0x82, 0x0C, 0x02, 0x00, 0x00,                 /* mov eax,[edx+0x20C]    the records  */
    0x8B, 0x4D, 0x88,                                   /* mov ecx,[ebp-0x78]                  */
    0x8B, 0x14, 0x88,                                   /* mov edx,[eax+ecx*4]                 */
    0x89, 0x55, 0x84,                                   /* mov [ebp-0x7C],edx     the record   */
    0x8B, 0x45, 0xF8,                                   /* mov eax,[ebp-8]        the operands */
    0x8B, 0x48, 0x04, 0x51,                             /* mov ecx,[eax+4]; push  the script   */
    0x8B, 0x55, 0x88, 0x52,                             /* mov edx,[ebp-0x78]; push            */
    0x8B, 0x45, 0x84, 0x50,                             /* mov eax,[ebp-0x7C]; push            */
    0xE8, 0x00, 0x00, 0x00, 0x00,                       /* call spawn_actor                    */
    0x83, 0xC4, 0x0C                                    /* add esp,0xC                         */
};
static const uint8_t MSK_SCRIPT_SPAWN[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0x00, 0x00, 0x00, 0x00,
    0xFF, 0xFF, 0xFF
};
_Static_assert(sizeof SIG_SCRIPT_SPAWN == sizeof MSK_SCRIPT_SPAWN,
               "the script spawn pattern and its mask are different lengths");
#define SCRIPT_SPAWN_CALL_OFFSET  0x2Eu

/* The placement record's two fields the rule reads. */
#define PLACEMENT_CLASS_OFFSET    0x34u
#define PLACEMENT_SCRIPT_OFFSET   0xA4u

static struct {
    uintptr_t spawn_actor;      /* where the stub goes on to */
    uint32_t  corrected;
} trade;

/* The script argument the spawner is to see. A record that cannot be read is passed on as asked. */
static int32_t __cdecl pick_script(uintptr_t placement, int32_t asked_script)
{
    int32_t class_id   = 0;
    int32_t own_script = 0;
    int32_t script;

    if (!memory_try_read(placement + PLACEMENT_CLASS_OFFSET, &class_id, sizeof class_id) ||
        !memory_try_read(placement + PLACEMENT_SCRIPT_OFFSET, &own_script, sizeof own_script)) {
        return asked_script;
    }
    script = trade_pickup_script(class_id, own_script, asked_script);
    if (script != asked_script) {
        ++trade.corrected;
        log_info("a script handed over a pickup of class %02X under script %d; it runs its own, "
                 "%d, so touching it collects it (%u this session)", (unsigned)class_id,
                 (int)asked_script, (int)own_script, (unsigned)trade.corrected);
    }
    return script;
}

/* Entered by the engine's own call: the return address, the record, its index, the script. Only
 * the script is rewritten, in place, and the jump leaves the return address where it was. */
static void __declspec(naked) script_spawn_stub(void)
{
    __asm {
        mov  eax, [esp + 12]
        push eax
        mov  eax, [esp + 8]
        push eax
        call pick_script
        add  esp, 8
        mov  [esp + 12], eax
        jmp  dword ptr [trade.spawn_actor]
    }
}

void trade_pickup_install(void)
{
    uintptr_t site;
    uintptr_t call;
    uintptr_t target = 0;

    if (!ini_read_bool("dialogue_menu_fix", "TradePickup", true)) {
        log_info("TradePickup is off: a pickup a trader hands over keeps the script it was given");
        return;
    }
    site = signature_find_unique(SIG_SCRIPT_SPAWN, MSK_SCRIPT_SPAWN, sizeof SIG_SCRIPT_SPAWN);
    if (site == 0) {
        log_warning("the script spawn did not resolve, so a blaster traded for the dragon tooth "
                    "can still vanish before it is collected");
        return;
    }
    call = site + SCRIPT_SPAWN_CALL_OFFSET;
    if (!patch_read_call_target(call, &target)) {
        log_warning("the script spawn at %08X does not call into the game, so it is left alone "
                    "and a blaster traded for the dragon tooth can still vanish", (unsigned)call);
        return;
    }
    trade.spawn_actor = target;
    if (patch_redirect_call(call, (const void *)script_spawn_stub) != PATCH_RESULT_OK) {
        log_warning("the script spawn at %08X could not be redirected, so a blaster traded for "
                    "the dragon tooth can still vanish", (unsigned)call);
        return;
    }
    log_info("a pickup handed over by a script keeps its own script: the call at %08X to the "
             "spawner at %08X is checked first", (unsigned)call, (unsigned)target);
}
