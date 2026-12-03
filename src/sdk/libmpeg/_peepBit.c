/* @orig func_00105258 0x00105258 */
#include "ps2types.h"

/*
 * func_00105258 (_peepBit)
 *
 * Peeks bits from an IPU/MPEG bitstream buffer.
 * If the current bit buffer is empty or doesn't have enough bits (param_1),
 * it waits for IPU_CTRL, resets timeout via func_001076E8 if needed,
 * triggers an IPU command (0x40000000 to IPU_CMD at 0x10002000), fetches
 * a new 32-bit word using func_00104FF0, resets the bit count to 32 (0x20),
 * and finally returns the requested bits right-shifted by (-param_1).
 */

extern s32 D_001DB624;
extern s32 D_001DBE9C;
extern s32 D_001DB5E4;
extern u8 D_001DB510[];
extern s32 D_001DBE98;

extern void _dispatchMpegCbNodata(s32);
extern s32 _waitIpuIdle64(void);

#define IPU_CTRL (*(volatile u32 *)0x10002010)
#define IPU_CMD  (*(volatile u32 *)0x10002000)

u32 _peepBit(s32 nbits) {
    if (D_001DB624 != 0 || D_001DBE9C < nbits) {
        s32 timeout = 0;

        while ((IPU_CTRL & 0x80004000) == 0x80000000) {
            if (timeout >= 5001) {
                _dispatchMpegCbNodata(D_001DB5E4);
                timeout = 0;
            } else {
                timeout++;
            }
        }

        IPU_CMD = 0x40000000;
        D_001DB624 = *(s32 *)&D_001DB510[0x10];
        D_001DBE98 = _waitIpuIdle64();
        D_001DBE9C = 0x20;
    }

    return (u32)D_001DBE98 >> (u32)(-nbits);
}
