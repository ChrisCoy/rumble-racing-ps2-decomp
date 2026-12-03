/* @orig func_001085F8 0x001085F8 */
#include "ps2types.h"

/*
 * Sets default quantization matrices for the IPU (Image Processing Unit).
 * Writes DMA channel 4 (IPU_TO) registers and dispatches IPU commands.
 */

extern s32 D_001DB5E4;

extern void _dispatchMpegCallback(s32, u32 *);
extern void _waitIpuIdle(void);
extern void _sendIpuCommand(u32);

void _setDefaultQM(u32 arg0, u32 arg1)
{
    u32 cmd[8];

    cmd[0] = 2;
    _dispatchMpegCallback(D_001DB5E4, cmd);
    _waitIpuIdle();

    *(volatile u32 *)0x10002000 = 0;
    _waitIpuIdle();

    *(volatile u32 *)0x1000B410 = arg1 & 0x0FFFFFFF;
    *(volatile u32 *)0x1000B420 = 4;
    *(volatile u32 *)0x1000B400 = 0x101;

    _sendIpuCommand(arg0);
    _waitIpuIdle();

    cmd[0] = 3;
    _dispatchMpegCallback(D_001DB5E4, cmd);
}
