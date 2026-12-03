/* @orig func_001B9B30 0x001B9B30 */
#include "ps2types.h"

extern s32 sceGsSyncPath(s32 mode);

/* Sends a scratchpad VIF1 packet configuring VU1 double-buffer BASE=0x80 / OFFSET=0x1C0 and syncs. */
void vu1_init_double_buffer(void)
{
    volatile u32 *spr = (volatile u32 *)0x70000000u;
    spr[0] = 0u;
    spr[1] = 0u;
    spr[2] = 0u;
    spr[3] = 0u;
    spr[0] = 0x70000001u; /* DMA END, qwc=1 */
    spr[4] = 0u;          /* VIF NOP */
    spr[5] = 0x10000000u; /* VIF FLUSHE */
    spr[6] = 0x03000080u; /* VIF BASE 0x80 */
    spr[7] = 0x020001c0u; /* VIF OFFSET 0x1C0 */
    *(volatile u32 *)0x10009020u = 0u;
    *(volatile u32 *)0x10009030u = 0xf0000000u; /* SPR TADR */
    *(volatile u32 *)0x1000e010u = 2u;
    *(volatile u32 *)0x10009000u = 0x105u;      /* STR | CHAIN | DIR=SPR->VIF1 */
    sceGsSyncPath(0);
}
