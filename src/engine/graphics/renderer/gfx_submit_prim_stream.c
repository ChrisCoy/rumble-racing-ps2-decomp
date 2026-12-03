/* @orig func_001BE120 0x001BE120 */
#include "ps2types.h"

/*
 * Builds DMA packet display list chunks from two input vertex/packet streams
 * and submits them via func_0012C770.
 */

extern u32 gs_payload_cursor(void);  /* original sets $a0=12000; callee ignores it */
extern void gs_payload_commit(u32 count);

typedef struct {
    u128 quad;
} Quad;

void gfx_submit_prim_stream(Quad *srcA, Quad *srcB, s32 count) {
    u32 *base;
    u32 *destB;
    u32 *destA;
    s32 chunkSize;
    s32 i;
    u64 dmaTag;
    u32 regVal;

    base = (u32 *)gs_payload_cursor();
    destB = base;

    if (count != 0) {
        do {
            chunkSize = 60;
            if (count < 61) {
                chunkSize = count;
            }

            destB[0] = 0;
            destB[1] = 0;
            destB[2] = 0;
            destB[3] = ((chunkSize * 3 + 2) << 16) | 0x6C008000;

            destB[4] = 1;
            destB[5] = 0;
            destB[6] = 0;
            destB[7] = 0;

            dmaTag = ((u64)0x30024000 << 32) | 0x8000 | (u64)(s64)chunkSize;
            *(u64 *)&destB[8] = dmaTag;

            destA = destB + 12;
            *(u64 *)&destB[10] = (u64)0x412;

            destB = destB + (chunkSize << 3) + 12;
            count -= chunkSize;

            if (chunkSize > 0) {
                for (i = 0; i < chunkSize; i++) {
                    *(Quad *)destA = *srcA;
                    *(Quad *)destB = *srcB;

                    regVal = destB[2];
                    if (i < 2) {
                        destB[2] = regVal & ~1;
                    } else {
                        destB[2] = regVal | 1;
                    }

                    destA += 4;
                    destB += 4;
                    srcB++;
                    srcA++;
                }
            }

            destB[0] = 0;
            destB[1] = 0;
            destB[2] = 0;
            destB[3] = 0x17000000;
            destB += 4;
        } while (count != 0);
    }

    gs_payload_commit((u32)((u8 *)destB - (u8 *)base) >> 4);
}
