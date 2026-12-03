/* @orig func_001A7650 0x001A7650 */
#include "ps2types.h"

extern void pad_poll_all(void);
extern u32 pad_get_buttons(u32 port);

#define PAD_BTN_START   0x0800
#define PAD_BTN_CONFIRM 0x0040

/*
 * Polls both DualShock ports and returns 1 if Start (0x800) or Confirm (0x40)
 * is newly pressed on either armed port. If armed_mask is non-null, bits 0/1
 * track whether ports 0/1 have been released since entry before accepting input.
 */
s32 pad_poll_confirm_any(u32 unused, u32 *armed_mask)
{
    u32 port0_armed = 1;
    u32 port1_armed = 1;
    u32 pad0;
    u32 pad1;

    if (armed_mask != NULL) {
        port0_armed = *armed_mask & 1;
        port1_armed = *armed_mask & 2;
    }

    pad_poll_all();
    pad0 = pad_get_buttons(0);
    pad1 = pad_get_buttons(1);

    if (port0_armed == 0) {
        if ((pad0 & PAD_BTN_START) == 0) {
            if ((pad0 & PAD_BTN_CONFIRM) == 0) {
                *armed_mask |= 1;
            }
        }
        pad0 = 0;
    }

    if (port1_armed == 0) {
        if ((pad1 & PAD_BTN_START) == 0) {
            if ((pad1 & PAD_BTN_CONFIRM) == 0) {
                *armed_mask |= 2;
            }
        }
        pad1 = 0;
    }

    if ((pad0 & PAD_BTN_START) != 0 || (pad0 & PAD_BTN_CONFIRM) != 0 ||
        (pad1 & PAD_BTN_START) != 0 || (pad1 & PAD_BTN_CONFIRM) != 0) {
        return 1;
    }

    return 0;
}
