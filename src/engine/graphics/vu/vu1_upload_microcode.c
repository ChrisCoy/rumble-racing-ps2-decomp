/* @orig func_001B9AE0 0x001B9AE0 */
#include "ps2types.h"
/* Tail-call thunk: keep frameless jump to match original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern volatile u32 D_10009000; /* D1_CHCR (VIF1) */
extern volatile u32 D_10009020; /* D1_QWC */
extern volatile u32 D_10009030; /* D1_TADR */
extern volatile u32 D_1000E010; /* D_STAT */
extern u8 D_001D8730[];         /* VU1 microcode DMA chain */
extern s32 sceGsSyncPath(s32 mode);

/* Uploads the VU1 microcode DMA chain at D_001D8730 via VIF1 channel 1 and waits for completion. */
void vu1_upload_microcode(void)
{
    D_10009020 = 0;
    D_10009030 = (u32)D_001D8730 & 0x0FFFFFFF;
    D_1000E010 = 2;
    D_10009000 = 0x145; /* STR | CHAIN | TTE | DIR=mem->VIF1 */
    sceGsSyncPath(0);
}
