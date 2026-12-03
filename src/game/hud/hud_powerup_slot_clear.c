/* @orig func_001D41F0 0x001D41F0 */
#include "ps2types.h"

/* Callee declarations */
extern void hud_powerup_a_anim_exit(u32 a0, u32 a1, s32 a2);
extern void hud_widget_stop_blink(u32 a0);
extern void hud_powerup_a_remove_and_shift(u32 a0, s32 a1);

/* Global pointer reference at -0x2820($gp) -> 0x001EEED0 */
extern u8* g_hud_mgr;

/*
 * func_001D41F0
 *
 * Computes base addresses from indices param_1 and param_2 into a global table,
 * retrieves parameters, and invokes three subroutines in sequence.
 * Table stride for param_1 is 0xD20 (3360) bytes, offset by 0x640.
 * Table stride for param_2 is 8 bytes, offset by 0xBB0.
 */
void hud_powerup_slot_clear(s32 param_1, s32 param_2)
{
    u8 *base;
    u8 *slot;

    base = g_hud_mgr + (param_1 * 0xD20) + 0x640;
    slot = base + (param_2 * 8) + 0xBB0;

    hud_powerup_a_anim_exit((u32)base, *(u32 *)(slot + 4), param_2);
    hud_widget_stop_blink((u32)slot);
    hud_powerup_a_remove_and_shift((u32)base, param_2);
}
