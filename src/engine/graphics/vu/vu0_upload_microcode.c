#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j sceGsSyncPath. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void sceGsSyncPath(u32 mode, u32 timeout); /* func_00100AB0 */

extern volatile u32 D_10008000; /* DMAC_0_VIF0_CHCR */
extern volatile u32 D_10008020; /* DMAC_0_VIF0_QWC */
extern volatile u32 D_10008030; /* DMAC_0_VIF0_TADR */
extern volatile u32 D_1000E010; /* DMAC_STAT */

#define VU0_MICROCODE_CHAIN_ADDR 0x001D7C00
#define DMAC_CHCR_CHAIN_START    0x145

/*
 * vu0_upload_microcode (@orig func_0017F080)
 *
 * Starts a VIF0 chain DMA transfer from 0x001D7C00 to upload VU0 microcode,
 * clears DMAC_STAT channel 0, and waits via sceGsSyncPath(0, 0).
 */
void vu0_upload_microcode(void)
{
    D_10008020 = 0;
    D_10008030 = VU0_MICROCODE_CHAIN_ADDR;
    D_1000E010 = 2;
    D_10008000 = DMAC_CHCR_CHAIN_START;
    sceGsSyncPath(0, 0);
}
