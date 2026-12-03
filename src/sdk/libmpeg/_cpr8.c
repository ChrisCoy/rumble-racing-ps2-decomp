/* @orig func_00106628 0x00106628 */
#include "ps2types.h"

/* DMA hardware registers */
#define D9_CHCR (*(volatile u32 *)0x1000D400)
#define D9_MADR (*(volatile u32 *)0x1000D410)
#define D9_QWC  (*(volatile u32 *)0x1000D420)
#define D9_SADR (*(volatile u32 *)0x1000D480)

#define D8_CHCR (*(volatile u32 *)0x1000D000)
#define D8_MADR (*(volatile u32 *)0x1000D010)
#define D8_QWC  (*(volatile u32 *)0x1000D020)
#define D8_SADR (*(volatile u32 *)0x1000D080)

extern void *D_001DB5E4;
extern s32 D_001DB7AC;

struct ContextData {
    u8 pad0[0x40];
    void *inner;
};

struct InnerData {
    u8 pad0[0xD8];
    u32 srcAddr;   /* 0xD8 */
    u8 padD4[4];
    s32 flagE0;    /* 0xE0 */
    s32 stepE4;    /* 0xE4 */
};

/*
 * func_00106628 (_cpr8)
 * Performs DMA transfers between scratchpad RAM (SPR) and main memory.
 * D9: to SPR (channel 9, from SPR to mem / from mem to SPR)
 * D8: from SPR (channel 8)
 */
void _cpr8(u32 *param) {
    struct ContextData *ctx = (struct ContextData *)D_001DB5E4;
    struct InnerData *inner = (struct InnerData *)ctx->inner;
    u32 dstAddr = param[0] & 0x0FFFFFFF;
    u32 srcBase = inner->srcAddr & 0x0FFFFFFF;
    s32 e0;
    s32 strideDst;
    s32 strideSrc;
    s32 loops;
    s32 i;

    if (D_001DB7AC == 3) {
        e0 = inner->flagE0;
        strideDst = param[4] * 0x180;
        if (e0 != 0) {
            strideSrc = (e0 >> 4) * 0x180;
        } else {
            strideSrc = strideDst;
        }
        loops = 1;
    } else {
        e0 = inner->flagE0;
        if (e0 != 0) {
            strideDst = ((s32)param[4] >> 1) * 0x180;
            strideSrc = (e0 >> 4) * 0xC0;
            loops = 2;
        } else {
            strideDst = param[4] * 0x180;
            strideSrc = strideDst;
            loops = 1;
        }
    }

    if (loops == 0) {
        return;
    }

    for (i = 0; i < loops; i++) {
        s32 count = (s32)param[3];
        s32 j = 0;
        u32 currentSrc = srcBase;

        if (count > 0) {
            s32 qwc = strideDst >> 4;
            do {
                D9_SADR = 0;
                D9_MADR = dstAddr;
                D9_QWC = qwc;
                dstAddr += strideDst;
                D9_CHCR = 0x101;
                j++;

                while (D9_CHCR & 0x100) {
                    /* wait */
                }

                D8_SADR = 0;
                D8_MADR = currentSrc;
                D8_QWC = qwc;
                D8_CHCR = 0x100;

                count = (s32)param[3];

                while (D8_CHCR & 0x100) {
                    /* wait */
                }

                while (D8_QWC != 0) {
                    /* wait */
                }

                currentSrc += strideSrc;
            } while (j < count);
        }

        srcBase += inner->stepE4 * 0xC0;
    }
}
