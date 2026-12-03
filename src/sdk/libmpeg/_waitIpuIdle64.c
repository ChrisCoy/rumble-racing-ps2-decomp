/* @orig func_00104FF0 0x00104FF0 */
#include "ps2types.h"

extern void _dispatchMpegCbNodata(s32 arg0);
extern s32 D_001DB5E4;

// 0x10002000 is IPU_CMD (64-bit), 0x10002010 is IPU_CTRL (32-bit)
#define REG_IPU_CMD  (*(volatile s64 *)0x10002000)
#define REG_IPU_CTRL (*(volatile u32 *)0x10002010)

/*
 * func_00104FF0 (_waitIpuIdle64)
 * Waits for the IPU to become idle, periodically calling func_001076E8 every 5000 iterations.
 */
s64 _waitIpuIdle64(void) {
    s64 cmd = (s64)ps2_ld64(0x10002000);
    s32 count = 0;

    if (cmd < 0) {
        while ((REG_IPU_CTRL & 0x4000) == 0) {
            if (count >= 5001) {
                _dispatchMpegCbNodata(D_001DB5E4);
                count = 0;
            } else {
                count++;
            }

            cmd = (s64)ps2_ld64(0x10002000);
            if (cmd >= 0) {
                break;
            }
        }
    }

    return cmd;
}
