/* @orig func_00188ED0 0x00188ED0 */
#include "ps2types.h"

extern u8 pad_get_type(s32 port); /* func_00123160 */
extern u32 pad_get_buttons(s32 port); /* func_00123110 */

extern u8 *D_0000120C; /* $gp+0x120C (D_001F28FC frontend state) */
extern s16 D_00001304; /* input lock counter */

#define UI_FACE_BTN_MASK (0x40u | 0x10u | 0x80u | 0x20u)

/**
 * ui_pad_poll - read both controller ports into D_001F28FC (+0xE4), edge-detect face buttons, and clear pressed flags.
 *
 * Face buttons (0x10/0x20/0x40/0x80) only fire on their initial press edge (tracked per port at +0xF6).
 * Clears per-frame pressed flags (+0xF4) before ui_pad_button_hit queries them.
 * 21 callers.
 * @orig func_00188ED0
 */
void ui_pad_poll(void) {
    s32 port;
    for (port = 0; port < 2; port++) {
        *(u32 *)(D_0000120C + 0xE4 + port * 4) = 0;
        if (D_00001304 == 0 && *(s8 *)(D_0000120C + 0xF9) == 0 && pad_get_type(0) >= 2) {
            u32 buttons = pad_get_buttons(port);
            *(u32 *)(D_0000120C + 0xE4 + port * 4) = buttons;

            u32 *btn_ptr = (u32 *)(D_0000120C + 0xE4 + port * 4);
            u32 mask = *btn_ptr;
            if (mask & 0x40 || mask & 0x10 || mask & 0x80 || mask & 0x20) {
                if (*(u8 *)(D_0000120C + 0xF6 + port) == 0) {
                    *btn_ptr = 0;
                    *btn_ptr = pad_get_buttons(port);
                    *(u8 *)(D_0000120C + 0xF6 + port) = 1;
                } else {
                    if (mask & 0x40) {
                        *btn_ptr ^= 0x40;
                    }
                    if (*(u32 *)(D_0000120C + 0xE4 + port * 4) & 0x10) {
                        *btn_ptr ^= 0x10;
                    }
                    if (*(u32 *)(D_0000120C + 0xE4 + port * 4) & 0x80) {
                        *btn_ptr ^= 0x80;
                    }
                    if (*(u32 *)(D_0000120C + 0xE4 + port * 4) & 0x20) {
                        *btn_ptr ^= 0x20;
                    }
                }
            } else {
                if (*(u8 *)(D_0000120C + 0xF6 + port) != 0) {
                    *(u8 *)(D_0000120C + 0xF6 + port) = 0;
                }
            }
        }
        *(u8 *)(D_0000120C + 0xF4 + port) = 0;
    }
}
