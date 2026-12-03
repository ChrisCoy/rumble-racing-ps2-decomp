/* @orig func_00105390 0x00105390 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void _dispatchMpegCbNodata(u32); /* func_001076E8 */
extern s64 _waitIpuIdle64(void); /* func_00104FF0 */

/*
 * External data declarations
 */
extern u32 D_001DB5E4;
extern u32 D_001DB510[];
extern u32 D_001DB624;
extern s32 D_001DBE98;
extern s32 D_001DBE9C;

/*
 * func_00105390 (_flushBuf)
 *
 * Flushes or initializes the IPU buffer/command by waiting until the IPU is ready
 * (monitoring IPU_CTRL at 0x10002010), calling a recovery/timeout handler every 5001 iterations,
 * then sending the command to IPU_CMD (0x10002000), updating internal tracking state,
 * and calling func_00104FF0.
 */
void _flushBuf(u32 cmd) {
    volatile u32 *ipu_ctrl = (volatile u32 *)0x10002010;
    volatile u32 *ipu_cmd = (volatile u32 *)0x10002000;
    s32 count = 0;
    u32 full_cmd;
    u32 val;

    while ((*ipu_ctrl & 0x80004000) == 0x80000000) {
        if (count >= 5001) {
            _dispatchMpegCbNodata(D_001DB5E4);
            count = 0;
        }
        count++;
    }

    full_cmd = cmd | 0x40000000;
    *ipu_cmd = full_cmd;

    val = D_001DB510[full_cmd >> 28];
    D_001DB624 = val;

    D_001DBE98 = (s32)_waitIpuIdle64();
    D_001DBE9C = 0x20;
}
