#include "ps2types.h"

/* Starts a normal-mode DMA transfer on channel 3 (fromIPU) for `num_macroblocks` 16x16 blocks. */
void ipu_dma_from_ipu_start(u32 dst_addr, u32 num_macroblocks)
{
    *(volatile u32 *)0x1000B010 = (dst_addr << 4) >> 4;
    *(volatile u32 *)0x1000B020 = (num_macroblocks << 10) >> 4;
    *(volatile u32 *)0x1000E010 = 8;
    *(volatile u32 *)0x1000B000 = 0x100;
}
