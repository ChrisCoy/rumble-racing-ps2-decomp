/* @orig func_001054A8 0x001054A8 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 _waitIpuIdle64(void);
extern void _dispatchMpegCbNodata(u32);

/*
 * Globals / Hardware Registers:
 * 0x10002010: IPU_CTRL
 * 0x10002000: IPU_CMD
 * 0x001db5e4: (0x001e0000 - 0x4a1c)
 * 0x001db624: (0x001e0000 - 0x49dc)
 * 0x001dbe9c: (0x001e0000 - 0x4164)
 * 0x001dbe98: (0x001e0000 - 0x4168)
 * 0x001db510: (0x001e0000 - 0x4af0)
 */
#define IPU_CTRL (*(volatile u32 *)0x10002010)
#define IPU_CMD  (*(volatile u32 *)0x10002000)

extern u32 D_001DB5E4;
extern u32 D_001DB624;
extern s32 D_001DBE9C;
extern s32 D_001DBE98;
extern u32 D_001DB510[];

/*
 * func_001054A8:
 * Reads the next bits (up to 32) from the PS2 IPU (Image Processing Unit) bitstream.
 * Waits for IPU ready status, flushes/refills the buffer if needed or if requested
 * bit count exceeds available bits, commands IPU to advance bits, and returns
 * the extracted bits.
 */
u32 _nextBit(u32 numBits) {
    u32 ctrl;
    s32 count;
    u32 result;
    u32 cmd;

    count = 0;
    ctrl = IPU_CTRL;
    while ((ctrl & 0x80004000) == 0x80000000) {
        if (count >= 5001) {
            _dispatchMpegCbNodata(D_001DB5E4);
            count = 0;
        }
        count++;
        ctrl = IPU_CTRL;
    }

    if (D_001DB624 != 0 || D_001DBE9C < (s32)numBits) {
        IPU_CMD = 0x40000000;
        D_001DB624 = D_001DB510[4]; /* offset 0x10 is index 4 */
        D_001DBE98 = (s32)(s64)_waitIpuIdle64();
    }

    D_001DBE9C = 32;
    cmd = numBits | 0x40000000;
    result = (u32)D_001DBE98 >> (32 - numBits);
    IPU_CMD = cmd;
    D_001DB624 = D_001DB510[cmd >> 28];
    D_001DBE98 = (s32)(s64)_waitIpuIdle64();

    return result;
}
