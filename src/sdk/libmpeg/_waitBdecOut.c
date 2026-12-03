/* @orig func_00103CD0 0x00103CD0 */
#include "ps2types.h"

/* Hardware registers and memory addresses */
#define REG_IPU_CTRL              (*(volatile u32 *)0x10002010)
#define REG_IPU_BP                (*(volatile u32 *)0x10002020)
#define REG_IPU_TOP               (*(volatile s64 *)0x10002030)
#define REG_DMAC_3_IPU_FROM_CHCR  (*(volatile u32 *)0x1000B000)
#define REG_DMAC_3_IPU_FROM_QWC   (*(volatile u32 *)0x1000B020)
#define REG_DMAC_4_IPU_TO_CHCR    (*(volatile u32 *)0x1000B400)
#define REG_DMAC_4_IPU_TO_QWC     (*(volatile u32 *)0x1000B420)
#define REG_DMAC_ENABLER          (*(volatile u32 *)0x1000F520)
#define REG_DMAC_ENABLEW          (*(volatile u32 *)0x1000F590)

extern u32 D_001DB5E4;
extern s32 D_001DBE98;
extern s32 D_001DBE9C;
extern u8  D_001E5F50[];

extern void _waitIpuIdle(void);
extern void _dispatchMpegCallback(u32, u32 *);
extern void _Error(void *);

/**
 * _waitBdecOut - Waits for IPU / BDEC DMA output completion and handles state/reset.
 */
s32 _waitBdecOut(void) {
    s32 ret = 1;
    u32 msg[4];
    s64 top;
    u32 bp;
    u32 status;

    _waitIpuIdle();

    if (REG_DMAC_3_IPU_FROM_QWC != 0) {
        while ((REG_IPU_CTRL & 0x4000) == 0) {
            if (REG_DMAC_4_IPU_TO_QWC == 0 && (REG_DMAC_4_IPU_TO_CHCR & 0x100) == 0) {
                msg[0] = 1;
                _dispatchMpegCallback(D_001DB5E4, msg);
            }
            if (REG_DMAC_3_IPU_FROM_QWC == 0) {
                break;
            }
        }
    }

    top = (s64)ps2_ld64(0x10002030);
    bp = REG_IPU_CTRL; /* reused address register in asm, loaded from 0x10002020 */
    bp = REG_IPU_BP;
    D_001DBE98 = (s32)top;

    if (top < 0) {
        u32 rem = bp & 0x1F;
        if (rem != 0) {
            D_001DBE9C = 0x20 - rem;
        } else {
            D_001DBE9C = 0;
        }
    } else {
        D_001DBE9C = 0x20;
    }

    if ((REG_IPU_CTRL & 0x4000) != 0) {
        _Error(D_001E5F50);

        msg[0] = 2;
        _dispatchMpegCallback(D_001DB5E4, msg);

        REG_IPU_CTRL = 0x40000000;

        msg[0] = 3;
        _dispatchMpegCallback(D_001DB5E4, msg);

        do {
            __asm__ volatile(".word 0x42000039");
            __asm__ volatile(".word 0x0000040f" : : : "memory");
            __asm__ volatile("mfc0 %0, $12" : "=r"(status));
        } while ((status & 0x10000) != 0);

        REG_DMAC_ENABLEW = REG_DMAC_ENABLER | 0x10000;
        REG_DMAC_3_IPU_FROM_CHCR = 0;
        REG_DMAC_ENABLEW = REG_DMAC_ENABLER & ~0x10000;

        __asm__ volatile(".word 0x42000038");

        ret = 0;
        REG_DMAC_3_IPU_FROM_QWC = 0;
    }

    return ret;
}
