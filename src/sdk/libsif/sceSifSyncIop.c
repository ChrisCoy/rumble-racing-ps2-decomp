/* @orig func_0010E3C8 0x0010E3C8 */
#include "ps2types.h"

extern void sceSifSetReg(s32 reg, u32 val);
extern u32 sceSifGetReg(s32 reg);
extern void sceTty_reset_and_init(void);

/*
 * Synchronizes with the IOP by checking SIF register 4 for bit 0x40000.
 * If set, clears/acknowledges the bit, runs post-sync setup, and returns 1;
 * otherwise returns 0.
 */
s32 sceSifSyncIop(void)
{
    if ((sceSifGetReg(4) & 0x40000) == 0) {
        return 0;
    }

    sceSifSetReg(4, 0x40000);
    sceTty_reset_and_init();
    return 1;
}
