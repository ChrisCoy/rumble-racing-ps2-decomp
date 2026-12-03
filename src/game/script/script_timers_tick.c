/* @orig func_00126A40 0x00126A40 */
#include "ps2types.h"

extern s32 *D_00000AD8; /* 32 script cooldown timers */

/* Advances all 32 active script cooldown timers by dt, clamping values below 5 to 0. */
void script_timers_tick(s32 dt) {
    s32 *timer = D_00000AD8;
    s32 i = 0;

    do {
        s32 val = *timer;
        if (val > 0) {
            val -= dt;
            if (val < 5) {
                val = 0;
            }
            *timer = val;
        }
        i++;
        timer++;
    } while (i < 32);
}
