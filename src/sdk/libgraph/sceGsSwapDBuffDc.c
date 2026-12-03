/* @orig func_00101ED8 0x00101ED8 */
#include "ps2types.h"

extern void sceGsPutDispEnv(u8 *p);
extern void sceGsPutDrawEnv(u8 *p);

/*
 * sceGsSwapDBuffDc: Swaps display buffer data/context for double-buffering.
 * param_1: pointer to double buffer structure
 * param_2: buffer index/flag (0 or 1)
 */
void sceGsSwapDBuffDc(u8 *db, u32 id)
{
    u32 index = id & 1;

    sceGsPutDispEnv(db + index * 0x28);
    if (index != 0) {
        sceGsPutDrawEnv(db + 0x1c0);
    } else {
        sceGsPutDrawEnv(db + 0x50);
    }
}
