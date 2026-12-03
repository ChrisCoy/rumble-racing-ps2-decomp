/* @orig func_0015E2D0 0x0015E2D0 */
#include "ps2types.h"

/*
 * func_0015E2D0
 *
 * Updates trail/particle/ribbon effect geometry and vertex buffer entries.
 * Manages an entry index table and computes extruded quad vertices via COP2 (VU0 macro)
 * operations when the mode parameter is non-zero.
 *
 * Note: Uses VU0/COP2 instructions for vector cross products, normalization,
 * and vertex extrusion. Written with inline assembly where COP2 / VU0 macro operations
 * and 128-bit quadword transfers are required.
 */

extern void skidmark_commit_strip_segment(void *ctx, s32 mode, s32 flag); /* func_0015DF90 */

void skidmark_extrude_vertex(void *ctx, void *param_2, void *param_3, void *param_4, void *param_5, s32 mode) {
    u8 *c = (u8 *)ctx;
    u8 *p2 = (u8 *)param_2;
    u8 *p3 = (u8 *)param_3;
    u8 *p4 = (u8 *)param_4;
    u8 *p5 = (u8 *)param_5;
    u8 b;
    s32 count;

    *(f32 *)(p2 + 0x20) = 1.0f;
    *(f32 *)(p2 + 0x24) = *(f32 *)(c + 0x44);

    b = (u8)mode;
    if (b == 0) {
        s16 h = *(s16 *)(c + 0x72);
        u8 *slotBase = *(u8 **)(c + 0x8c) + ((h * 12 + h) * 2);
        s32 emptyIdx = -1;
        s32 i;
        u8 val;

        /* 128-bit copy from param_3 to param_2 */
        *(u128 *)p2 = *(u128 *)p3;

        for (i = 0; i < 5; i++) {
            u8 *entry = slotBase + i * 4;
            u16 countVal = *(u16 *)(entry + 8);
            if (countVal == 0) {
                emptyIdx = i;
            } else if (*(u16 *)(entry + 6) == (u16)c[0x38]) {
                emptyIdx = -1;
                *(u16 *)(entry + 8) = countVal + 1;
                break;
            }
        }

        if (emptyIdx != -1) {
            u8 *entry = slotBase + emptyIdx * 4;
            *(u16 *)(entry + 6) = (u16)c[0x38];
            *(u16 *)(entry + 8) += 1;
        }

        val = c[0x38];
        *(u16 *)(p2 + 0x28) = (u16)val;
        return;
    }

    if (b == 1) {
        /* 128-bit copy from param_2 to param_3 */
        *(u128 *)p3 = *(const u128 *)p2;
    } else {
        s16 h = *(s16 *)(c + 0x72);
        u8 *slotBase = *(u8 **)(c + 0x8c) + ((h * 12 + h) * 2);
        s32 emptyIdx = -1;
        s32 i;
        u8 val;

        for (i = 0; i < 5; i++) {
            u8 *entry = slotBase + i * 4;
            u16 countVal = *(u16 *)(entry + 8);
            if (countVal == 0) {
                emptyIdx = i;
            } else if (*(u16 *)(entry + 6) == (u16)c[0x38]) {
                emptyIdx = -1;
                *(u16 *)(entry + 8) = countVal + 1;
                break;
            }
        }

        if (emptyIdx != -1) {
            u8 *entry = slotBase + emptyIdx * 4;
            *(u16 *)(entry + 6) = (u16)c[0x38];
            *(u16 *)(entry + 8) += 1;
        }

        val = c[0x38];
        *(u16 *)(p2 + 0x28) = (u16)val;
    }

    if (*(s32 *)(c + 0x98) >= 0x43) {
        skidmark_commit_strip_segment(ctx, 1, 0);
    }

    count = *(s32 *)(c + 0x98);
    {
        u8 *vtxOut = c + 0xa0 + count * 16;
        u8 *colOut = c + 0x500 + count * 4;
        u8 alpha;

        {
            const f32 *fp4 = (const f32 *)p4;
            const f32 *fp5 = (const f32 *)p5;
            const f32 *fp3 = (const f32 *)p3;
            f32 *vout0 = (f32 *)vtxOut;
            f32 *vout1 = (f32 *)(vtxOut + 0x10);
            f32 cx = fp4[1] * fp5[2] - fp4[2] * fp5[1];
            f32 cy = fp4[2] * fp5[0] - fp4[0] * fp5[2];
            f32 cz = fp4[0] * fp5[1] - fp4[1] * fp5[0];
            f32 len2 = cx * cx + cy * cy + cz * cz;
            f32 inv = (len2 > 0.0f) ? (1.0f / sqrtf(len2)) : 0.0f;
            f32 scale = *(const f32 *)(c + 0x84);
            f32 sx = cx * inv * scale;
            f32 sy = cy * inv * scale;
            f32 sz = cz * inv * scale;
            vout0[0] = fp3[0] + sx;
            vout0[1] = fp3[1] + sy;
            vout0[2] = fp3[2] + sz;
            vout0[3] = fp3[3];
            vout1[0] = fp3[0] - sx;
            vout1[1] = fp3[1] - sy;
            vout1[2] = fp3[2] - sz;
            vout1[3] = fp3[3];
        }

        *(f32 *)(vtxOut + 4) += 0.004f;
        *(f32 *)(vtxOut + 0x14) += 0.004f;

        if (*(s32 *)(c + 0x98) == 0) {
            alpha = 0;
        } else {
            alpha = (u8)(s32)(*(f32 *)(p2 + 0x24) * 128.0f);
        }

        colOut[0] = 0x80;
        colOut[1] = 0x80;
        colOut[2] = 0x81;
        colOut[3] = alpha;
        colOut[4] = 0x80;
        colOut[5] = 0x80;
        colOut[6] = 0x81;
        colOut[7] = alpha;

        *(s32 *)(c + 0x98) += 2;
    }
}
