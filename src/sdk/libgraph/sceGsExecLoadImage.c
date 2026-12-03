/* @orig func_001010F0 0x001010F0 */
#include "ps2types.h"

/* Callee declarations */
extern void printf(u32);

/**
 * sceGsExecLoadImage (0x001010F0)
 *
 * Executes a GS image transfer using GIF DMA channel (D2_CHCR / D2_MADR / D2_QWC).
 * Handles SPR (scratchpad) address mapping (0x70000000 -> 0x80000000 | offset).
 */
s32 sceGsExecLoadImage(void *image, void *data)
{
    volatile u32 *const d2_chcr = (volatile u32 *)0x1000A000;
    volatile u32 *const d2_madr = (volatile u32 *)0x1000A010;
    volatile u32 *const d2_qwc  = (volatile u32 *)0x1000A020;

    u32 count = 0;
    u32 addr;

    while (*d2_chcr & 0x100) {
        if (0x1000000 < count) {
            printf(0x1E5CA0);
            return -1;
        }
        count++;
    }

    *d2_qwc = 6;
    addr = (u32)image;
    if ((addr & 0x70000000) == 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    } else {
        addr = addr & 0x0FFFFFFF;
    }
    *d2_madr = addr;
    *d2_chcr = 0x101;

    while (*d2_chcr & 0x100) {
        if (0x1000000 < count) {
            printf(0x1E5CA0);
            return -1;
        }
        count++;
    }

    *d2_qwc = (u32)(*(u64 *)((u8 *)image + 0x50) & 0x7FFF);

    addr = (u32)data;
    if ((addr & 0x70000000) == 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    } else {
        addr = addr & 0x0FFFFFFF;
    }
    *d2_madr = addr;
    *d2_chcr = 0x101;

    return 0;
}
