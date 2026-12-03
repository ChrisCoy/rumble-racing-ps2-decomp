/* @orig func_00189090 0x00189090 */
#include "ps2types.h"

extern u8 *D_001F28FC;
extern u32 D_001F22B8; /* UI repeat timer */

/**
 * ui_pad_button_hit - test whether `port` (-1 = either port 0 or 1) pressed any button in `mask`.
 *
 * Reads per-port button words at D_001F28FC + 0xE4 + 4*port, sets pressed flag at +0xF4 + port,
 * and clears idle counters at +0x18 / +0x1C. When `use_repeat` != 0, enforces a 0xFA-tick repeat
 * interval against +0xEC + 4*port. Mask 0x40 also records the triggering port in +0xF8.
 * 21 callers.
 * @orig func_00189090
 */
u32 ui_pad_button_hit(u32 mask, s32 port, s32 use_repeat) {
    u8 triggered[2];
    s32 start;
    s32 end;
    s32 i;

    triggered[1] = 0;
    triggered[0] = 0;

    if (port == -1) {
        start = 0;
        end = 1;
    } else {
        start = port;
        end = port;
    }

    for (i = start; i <= end; i++) {
        u8 *base = D_001F28FC;
        u32 *btn_ptr = (u32 *)(base + 0xE4 + (i * 4));
        if ((*btn_ptr & mask) != 0) {
            base[0xF4 + i] = 1;

            u32 now = D_001F22B8;
            u32 *last_hit = (u32 *)(base + 0xEC + (i * 4));
            if ((now - *last_hit >= 0xFA) || (use_repeat == 0)) {
                *last_hit = now;
                triggered[i] = 1;
                if (mask == 0x40) {
                    base[0xF8] = (u8)i;
                }
            }

            *(u32 *)(base + 0x18) = 0;
            *(u32 *)(base + 0x1C) = 0;
        }
    }

    return (triggered[0] != 0) || (triggered[1] != 0);
}
