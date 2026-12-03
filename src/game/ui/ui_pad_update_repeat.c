/* @orig func_00189190 0x00189190 */
#include "ps2types.h"

typedef struct UiPadRepeatState {
    u8 pad_00[0xEC];
    s32 last_hit_time[2]; /* 0xEC */
    u8 pressed[2];        /* 0xF4 */
} UiPadRepeatState;

extern UiPadRepeatState *D_001F28FC;
extern s32 D_001F22B8; /* UI repeat timer */

/**
 * ui_pad_update_repeat - reset repeat timer for any port with no button held this frame.
 *
 * Sets last_hit_time[port] = now - 0xFA whenever pressed[port] == 0 so the next press triggers
 * immediately in ui_pad_button_hit.
 * 21 callers.
 * @orig func_00189190
 */
void ui_pad_update_repeat(void) {
    s32 port = 0;
    do {
        if (D_001F28FC->pressed[port] == 0) {
            D_001F28FC->last_hit_time[port] = D_001F22B8 - 0xFA;
        }
        port++;
    } while (port < 2);
}
