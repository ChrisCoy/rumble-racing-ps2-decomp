/* @orig func_00101F40 0x00101F40 */
#include "ps2types.h"

/* Unknown callees */
extern void _getAllRefs(s32 a0, s32 a1, s32 flags, s32 mode, s32 *pRefs, s32 *pIndices, s32 extra);
extern void _Error1(u32 a0, u32 a1);

/* External data references */
extern s32 D_001DB728;
extern s32 D_001DB708;
extern s32 D_001DB5DC;
extern s32 D_001DB7AC;
extern s32 *D_001DB844;
extern s32 *D_001DB848;
extern s32 *D_001DB84C;
extern u8 D_001DBBF8[];

#define DMAC_CHCR_ADDR 0x1000D400
#define DMAC_QWC_ADDR  0x1000D420
#define DMAC_TADR_ADDR 0x1000D430
#define DMAC_SADR_ADDR 0x1000D480

/**
 * _motionComp0 (func_00101F40)
 *
 * Motion compensation function. Computes block/macroblock coordinates,
 * waits for DMAC channel completion, configures DMA transfer for sprite/texture
 * data if needed, and updates per-context status and frame buffer offsets.
 */
s32 _motionComp0(s32 param_1, s32 param_2, u32 param_3, u32 param_4, s32 *pRefs, s32 *pIndices, s32 extra) {
    s32 y = param_1 / D_001DB728;
    s32 x = param_1 % D_001DB728;
    s32 is_odd = param_3 & 1;
    s32 idx;
    s32 offset;

    if (!is_odd) {
        if (param_4 - 1 > 2) {
            _Error1(0x001E5EB0, param_4);
            D_001DB708 = 1;
            return 0;
        }

        _getAllRefs(x << 4, y << 4, param_3, param_4, pRefs, pIndices, extra);

        while ((*(volatile u32 *)DMAC_CHCR_ADDR >> 8) & 1) {
            /* wait for DMA channel */
        }

        idx = *(s32 *)&D_001DBBF8[0x280];
        offset = idx * 0x140;

        s32 count = *(s32 *)(&D_001DBBF8[offset + 0x12C]);
        u64 *dst = (u64 *)((D_001DB5DC & 0x0FFFFFFF) | 0x20000000);

        if (count > 0) {
            s32 i;
            for (i = 0; i < count; i++) {
                s32 elem_offset = *(s32 *)&D_001DBBF8[0x280] * 0x140 + i * 4;
                s32 val1 = *(s32 *)&D_001DBBF8[elem_offset + 0x08];
                s32 val2 = *(s32 *)&D_001DBBF8[elem_offset + 0x18];
                u64 tag = (i == count - 1) ? 0 : 3;

                /* one DMA tag per qword: ref tag at +0, ref/refe tag at +0x10 */
                dst[0] = ((u64)(val1 & 0x0FFFFFFF) << 32) | 0x30000030ULL;
                dst[2] = ((u64)(val2 & 0x0FFFFFFF) << 32) | (tag << 28) | 0x30ULL;
                dst += 4;
            }
        }

        __asm__ volatile("sync");

        *(volatile u32 *)DMAC_SADR_ADDR = *(u32 *)(&D_001DBBF8[offset]);
        *(volatile u32 *)DMAC_TADR_ADDR = D_001DB5DC;
        *(volatile u32 *)DMAC_QWC_ADDR = 0;
        *(volatile u32 *)DMAC_CHCR_ADDR = 0x105;

        *(s32 *)(&D_001DBBF8[offset + 0x138]) = 1;
    } else {
        while ((*(volatile u32 *)DMAC_CHCR_ADDR >> 8) & 1) {
            /* wait for DMA channel */
        }

        offset = *(s32 *)&D_001DBBF8[0x280] * 0x140;
        *(s32 *)(&D_001DBBF8[offset + 0x138]) = 0;
    }

    offset = *(s32 *)&D_001DBBF8[0x280] * 0x140;

    if (param_2 == 1 && (param_3 & 2)) {
        *(s32 *)(&D_001DBBF8[offset + 0x134]) = param_2;
    } else {
        *(s32 *)(&D_001DBBF8[offset + 0x134]) = 0;
    }

    *(s32 *)(&D_001DBBF8[offset + 0x130]) = is_odd;

    if (D_001DB7AC == 3) {
        s32 *table = D_001DB844;
        *(s32 *)(&D_001DBBF8[offset + 0x128]) = table[0] + (x * table[4] + y) * 0x180;
    } else {
        s32 *table = (D_001DB7AC == 2) ? D_001DB84C : D_001DB848;
        *(s32 *)(&D_001DBBF8[offset + 0x128]) = table[0] + (x * table[4] + y) * 0x180;
    }

    return 1;
}
