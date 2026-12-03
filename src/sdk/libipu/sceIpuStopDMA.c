/* @orig func_00108920 0x00108920 */
#include "ps2types.h"

/* Pauses IPU DMA channels and saves IPU/DMA register state into out[0..8]. */
void sceIpuStopDMA(u32 *out) {
    ps2_di();
    *(volatile u32 *)0x1000F590u = *(volatile u32 *)0x1000F520u | 0x00010000u;
    *(volatile u32 *)0x1000B400u = 1;
    *(volatile u32 *)0x1000F590u = *(volatile u32 *)0x1000F520u & 0xFFFEFFFFu;
    ps2_ei();

    out[0] = *(volatile u32 *)0x1000B410u;
    out[1] = *(volatile u32 *)0x1000B430u;
    out[2] = *(volatile u32 *)0x1000B420u;
    out[3] = *(volatile u32 *)0x1000B400u;

    while (*(volatile u32 *)0x10002010u & 0xF0u) {
    }

    ps2_di();
    *(volatile u32 *)0x1000F590u = *(volatile u32 *)0x1000F520u | 0x00010000u;
    *(volatile u32 *)0x1000B000u = 0;
    *(volatile u32 *)0x1000F590u = *(volatile u32 *)0x1000F520u & 0xFFFEFFFFu;
    ps2_ei();

    out[4] = *(volatile u32 *)0x1000B010u;
    out[5] = *(volatile u32 *)0x1000B020u;
    out[6] = *(volatile u32 *)0x1000B000u;
    out[7] = *(volatile u32 *)0x10002020u;
    out[8] = *(volatile u32 *)0x10002010u;
}
