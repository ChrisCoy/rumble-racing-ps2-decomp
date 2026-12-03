/* @orig func_00107F78 0x00107F78 */
#include "ps2types.h"

/*
 * func_00107F78 (_sendDataToIPU)
 *
 * Sets up DMA tag packets in scratchpad/uncached memory to transfer data
 * to the IPU (Image Processing Unit) via DMA Channel 4 (to IPU / IPU_to_TADR).
 * Breaks down the transfer into chunks of up to 0xFFF40 bytes (or qwords),
 * builds DMAtags (source address, ID tag, QWC), and starts the DMA channel.
 */
void _sendDataToIPU(u32 addr, s32 size)
{
    u64 *tag = (u64 *)(0x20000000 | (0x1F5F80 & 0x0FFFFFFF));

    if (size > 0) {
        u32 max_chunk = 0x000FFF40;
        u32 mask = 0x0FFFFFFF;

        do {
            u32 chunk;
            s32 qwc;
            u64 id;

            if (max_chunk < (u32)size) {
                chunk = max_chunk;
            } else {
                chunk = (u32)size;
            }

            size -= chunk;

            /* Division/rounding to 16-byte QW: (chunk + 15) / 16 */
            if ((s32)(chunk + 15) > -1) {
                qwc = (s32)(chunk + 15) >> 4;
            } else {
                qwc = (s32)(chunk + 30) >> 4;
            }

            id = (size != 0) ? 3 : 0;

            *tag = ((u64)(addr & mask) << 32) | (id << 28) | (u32)qwc;

            addr += chunk;
            tag = (u64 *)((u8 *)tag + 0x10);
        } while (size > 0);
    }

    *(volatile u32 *)0x1000B430 = 0x1F5F80 & 0x0FFFFFFF; /* D4_TADR */
    *(volatile u32 *)0x1000B420 = 0;                      /* D4_QWC  */
    *(volatile u32 *)0x1000B400 = 0x105;                  /* D4_CHCR */
}
