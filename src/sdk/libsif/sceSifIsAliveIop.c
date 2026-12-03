/* @orig func_0010E3A0 0x0010E3A0 */
#include "ps2types.h"

extern u32 sceSifGetReg(s32 reg);

/* Returns non-zero if the IOP is alive (bit 16 set in SIF register 4). */
s32 sceSifIsAliveIop(void) {
    return (sceSifGetReg(4) & 0x10000) != 0;
}
