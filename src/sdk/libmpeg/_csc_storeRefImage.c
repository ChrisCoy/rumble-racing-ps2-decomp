/* @orig func_00107010 0x00107010 */
#include "ps2types.h"

/* Unknown callees */
extern void _sendIpuCommand(s32);
extern void _doCSC(u32, s32);
extern void _doCSC2(u32, s32);
extern void _dispatchMpegCallback(u32, u32 *);

/* Global variables */
extern u32 D_001DB5E4;

/*
 * func_00107010 (_csc_storeRefImage)
 *
 * Configures the IPU and DMA channel 4 (IPU_TO) to transfer image reference
 * data from the given image parameters, handling IPU control register state
 * and dispatching based on transfer block size.
 */
void _csc_storeRefImage(u32 *param_1)
{
    u32 stackBuf[8];
    u32 globalObj;
    u32 subObj;
    s32 totalBlocks;
    volatile u32 *ipuCtrl = (volatile u32 *)0x10002010;
    volatile u32 *dma4Madr = (volatile u32 *)0x1000B410;
    volatile u32 *dma4Qwc  = (volatile u32 *)0x1000B420;
    volatile u32 *dma4Chcr = (volatile u32 *)0x1000B400;

    globalObj = D_001DB5E4;
    subObj = *(u32 *)(globalObj + 0x40);

    stackBuf[0] = 2;
    totalBlocks = param_1[3] * param_1[4];
    _dispatchMpegCallback(globalObj, stackBuf);

    if (*ipuCtrl & 0x4000) {
        *ipuCtrl = 0x40000000;
    }

    while ((s32)*ipuCtrl < 0) {
        /* wait for IPU */
    }

    _sendIpuCommand(0);

    while ((s32)*ipuCtrl < 0) {
        /* wait for IPU */
    }

    *dma4Madr = *param_1 & 0x0FFFFFFF;
    *dma4Qwc = totalBlocks * 0x18;
    *dma4Chcr = 0x101;

    if (totalBlocks < 0x400) {
        _doCSC(*(u32 *)(subObj + 0xD8), totalBlocks);
    } else {
        _doCSC2(D_001DB5E4, totalBlocks);
    }

    stackBuf[0] = 3;
    _dispatchMpegCallback(D_001DB5E4, stackBuf);
}
