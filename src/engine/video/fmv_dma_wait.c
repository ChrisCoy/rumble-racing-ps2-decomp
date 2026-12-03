#include "ps2types.h"
#include "engine/video/fmv_dma.h"

extern volatile u32 D_1000E010; /* D_STAT */

/* Spins until DMAC D_STAT bit 2 (GIF channel 2) is set. */
void fmv_dma_wait(void)
{
    do {
    } while ((D_1000E010 & FMV_D_STAT_GIF_BIT) == 0);
}
