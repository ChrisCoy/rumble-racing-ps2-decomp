#include "ps2types.h"

extern volatile u32 D_1000B400; /* DMAC channel 4 (toIPU) CHCR */
extern volatile u32 D_1000B420; /* DMAC channel 4 (toIPU) QWC */
extern volatile u32 D_1000B430; /* DMAC channel 4 (toIPU) TADR */
extern volatile u32 D_1000E010; /* DMAC D_STAT */

/* Starts a chain-mode DMA transfer on channel 4 (toIPU) from tag address `tadr`. */
void ipu_dma_to_ipu_start(u32 tadr)
{
    D_1000B430 = tadr & 0x0FFFFFFF;
    D_1000B420 = 0;
    D_1000E010 = 0x10;
    D_1000B400 = 0x105;
}
