/* @orig func_0019F880 0x0019F880 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 ui_pad_button_hit(s32 button_mask, s32 port, s32 mode);

/*
 * Global variables
 */
extern u8 D_0022871A;
extern void *D_001F28FC; /* gp-relative pointer base */

/**
 * ui_menu_navigate - handle Up/Down/Left/Right pad input on a stride-0x20 menu item array.
 *
 * Updates the selected cursor in D_001F28FC[8] and returns non-zero when navigation occurred.
 * 8 callers.
 * @orig func_0019F880
 */
s32 ui_menu_navigate(u8 *items, s32 num_items) {
    u8 *state;
    s32 port;
    s32 result;
    s16 target_idx;

    result = 0;
    if (D_0022871A == 2) {
        port = -1;
    } else {
        port = 0;
    }

    state = (u8 *)D_001F28FC;

    /* Up (0x1000): previous item */
    if (ui_pad_button_hit(0x1000, port, 1) != 0) {
        if (state[8] != 0) {
            state[8]--;
        } else {
            state[8] = (u8)(num_items - 1);
        }
        *(s16 *)(state + 0xD0) = (s16)-0x1000;
        state[0xD2] = 1;
        result = 1;
    }
    /* Down (0x4000): next item */
    else if (ui_pad_button_hit(0x4000, port, 1) != 0) {
        if ((s32)state[8] == num_items - 1) {
            state[8] = 0;
        } else {
            state[8]++;
        }
        *(s16 *)(state + 0xD0) = (s16)-0x1000;
        state[0xD2] = 1;
        result = 1;
    }
    /* Left (0x40) */
    else if (ui_pad_button_hit(0x40, port, 1) != 0) {
        target_idx = *(s16 *)(items + (state[8] << 5) + 0x14);
        if (target_idx < 0) {
            result = -1;
        } else {
            *(s16 *)(state + 4) = target_idx;
            result = 1;
        }
    }
    /* Right (0x10) */
    else if (ui_pad_button_hit(0x10, port, 1) != 0) {
        target_idx = *(s16 *)(items + (state[8] << 5) + 0x16);
        if (target_idx >= 0) {
            *(s16 *)(state + 4) = target_idx;
            result = 1;
        }
    }

    return result;
}
