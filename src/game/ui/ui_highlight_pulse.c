/* @orig func_001A4800 0x001A4800 */
#include "ps2types.h"

extern u32 D_00001210;

/*
 * Calculates three output values based on a mode selector and a global counter / timer.
 * Mode 1: Triangular wave oscillating between 0 and 27 (period 56).
 * Mode 2: Wave with offset for param_1, and inverted phase for param_2 and param_3 (period 42).
 * Default: Sets constants (21, 21, 0).
 */
/**
 * ui_highlight_pulse - three animated values for a menu item's highlight colour, driven by the frame counter
 * (D_00001210 = $gp+0x1210). mode 1 (the selected item): all three follow a triangle wave 0..27 with period 56; mode 2: a
 * variant with period 42 (the first output offset by 8 / inverted); any other mode: the constants 21, 21, 0.
 * 16 callers pass `item == selected_item` as the mode and hand the three values to a colour routine.
 * @orig func_001A4800
 */
void ui_highlight_pulse(u32 *out1, u32 *out2, u32 *out3, s32 mode_in)
{
    s8 mode = (s8)mode_in;
    if (mode == 1) {
        u32 val = D_00001210;
        if ((val % 56) < 28) {
            u32 res = val % 28;
            *out3 = res;
            *out2 = res;
            *out1 = res;
        } else {
            u32 res = 27 - (val % 28);
            *out3 = res;
            *out2 = res;
            *out1 = res;
        }
    } else if (mode == 2) {
        u32 half = D_00001210 >> 1;
        if ((half % 42) < 21) {
            *out1 = (half % 21) + 8;
            *out2 = (D_00001210 >> 1) % 21;
            *out3 = (D_00001210 >> 1) % 21;
        } else {
            *out1 = 28 - (half % 21);
            *out2 = 20 - ((D_00001210 >> 1) % 21);
            *out3 = 20 - ((D_00001210 >> 1) % 21);
        }
    } else {
        *out1 = 21;
        *out2 = 21;
        *out3 = 0;
    }
}
