/* @orig func_00107E10 0x00107E10 */
#include "ps2types.h"

/*
 * func_00107E10: _clearEach
 * Disables interrupts, resets DMAC channels (IPU_FROM, IPU_TO, SPR_TO) CHCR & QWC,
 * resets the IPU controller, and calls func_00108C70(0, 0).
 */

extern u32 D_001DB83C;
extern u32 D_001DB624;

extern s32 sceIpuSync(s32 mode); /* func_00108C70 */

void _clearEach(void) {
    u32 status;
    u32 d_enable;

    D_001DB83C = 0;
    D_001DB624 = 1;

    /* Wait until Status.EDI (bit 16) is cleared under DI */
    do {
        __asm__ volatile(".word 0x42000039");
        __asm__ volatile(".word 0x0000040f");
        __asm__ volatile("mfc0 %0, $12" : "=r"(status));
    } while (status & 0x10000);

    /* Enable DMA master control / CPND */
    d_enable = *(volatile u32 *)0x1000F520;
    *(volatile u32 *)0x1000F590 = d_enable | 0x10000;

    /* Clear DMAC CHCR registers: D3_CHCR, D4_CHCR, D9_CHCR */
    *(volatile u32 *)0x1000B000 = 0;
    *(volatile u32 *)0x1000B400 = 0;
    *(volatile u32 *)0x1000D400 = 0;

    /* Disable DMA CPND */
    d_enable = *(volatile u32 *)0x1000F520;
    *(volatile u32 *)0x1000F590 = d_enable & ~0x10000;

    __asm__ volatile(".word 0x42000038");

    /* Clear DMAC QWC registers: D3_QWC, D4_QWC, D9_QWC */
    *(volatile u32 *)0x1000B020 = 0;
    *(volatile u32 *)0x1000B420 = 0;
    *(volatile u32 *)0x1000D420 = 0;

    /* Reset IPU_CTRL (0x10002010 = bit 30: reset) */
    *(volatile u32 *)0x10002010 = 0x40000000;

    sceIpuSync(0);
}
