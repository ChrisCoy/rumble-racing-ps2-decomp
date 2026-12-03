/* @orig func_00106CC0 0x00106CC0 */
#include "ps2types.h"

/*
 * Callee declarations and global references
 */
extern void _sendIpuCommand(u32);
extern void _dispatchMpegCallback(u32, u32 *);
extern u32 D_001DB5E4; /* 0x001e0000 - 0x4a1c = 0x001db5e4 */

/* PS2 Hardware Registers */
#define IPU_CTRL              (*(volatile s32 *)0x10002010)
#define DMAC_D3_CHCR          (*(volatile u32 *)0x1000B000)
#define DMAC_D3_MADR          (*(volatile u32 *)0x1000B010)
#define DMAC_D3_QWC           (*(volatile u32 *)0x1000B020)

/*
 * func_00106CC0 (_doCSC)
 *
 * Performs IPU Color Space Conversion (CSC) via DMAC channel 3 (from IPU):
 * 1. Waits for IPU to not be busy (IPU_CTRL >= 0).
 * 2. Programs DMAC channel 3 (MADR = src & 0x0FFFFFFF, QWC = blocks << 6, CHCR = 0x100).
 * 3. Calls func_00104F18 with spr/scratchpad address (blocks | 0x70000000).
 * 4. Calls func_00107698 with D_001DB5E4 and a temporary stack buffer containing 4.
 * 5. Polls DMAC channel 3 CHCR until DMA transfer completes (bit 8 clears).
 * 6. Waits again for IPU to complete processing (IPU_CTRL >= 0).
 */
void _doCSC(u32 srcAddr, u32 numBlocks)
{
    u32 temp[1];

    /* Wait for IPU ready */
    while (IPU_CTRL < 0) {
    }

    DMAC_D3_MADR = srcAddr & 0x0FFFFFFF;
    DMAC_D3_QWC = numBlocks << 6;
    DMAC_D3_CHCR = 0x100;

    _sendIpuCommand(0x70000000 | numBlocks);

    temp[0] = 4;
    _dispatchMpegCallback(D_001DB5E4, temp);

    /* Wait for DMAC channel 3 transfer to complete */
    while ((DMAC_D3_CHCR >> 8) & 1) {
    }

    /* Wait for IPU ready */
    while (IPU_CTRL < 0) {
    }
}
