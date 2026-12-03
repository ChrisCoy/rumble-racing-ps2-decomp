/* @orig func_00107168 0x00107168 */
#include "ps2types.h"

extern void sceIpuInit(void); /* func_00108CD8 */

/* Resets DMA channels and calls func_00108CD8. */
void sceMpegInit(void) {
    ps2_di();
    *(volatile u32 *)0x1000F590u = *(volatile u32 *)0x1000F520u | 0x00010000u;
    *(volatile u32 *)0x1000B000u &= 0xFFFFFEFFu;
    *(volatile u32 *)0x1000B400u &= 0xFFFFFEFFu;
    *(volatile u32 *)0x1000F590u = *(volatile u32 *)0x1000F520u & 0xFFFEFFFFu;
    ps2_ei();
    *(volatile u32 *)0x1000B020u = 0;
    *(volatile u32 *)0x1000B420u = 0;
    sceIpuInit();
}
