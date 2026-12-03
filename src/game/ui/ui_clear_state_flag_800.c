#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j func_001A0180. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void ui_draw_wave_background(s32 flag_mask);

/*
 * ui_clear_state_flag_800 (@orig func_0019BA80)
 *
 * Tail-calls func_001A0180(0x800) to clear UI state flag bit 0x800.
 */
void ui_clear_state_flag_800(void)
{
    ui_draw_wave_background(0x800);
}
