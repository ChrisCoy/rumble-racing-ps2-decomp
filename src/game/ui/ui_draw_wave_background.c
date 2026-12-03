/* @orig func_001A0180 0x001A0180 */
#include "ps2types.h"

/*
 * func_001A0180
 *
 * Updates grid deformation / wave surface vertex and texture coordinates
 * based on input parameter and sound/terrain height table buffers.
 */

/* Callee declarations */
extern s64 __divdi3(s64, s64);
extern f32 __floatdisf(s64);
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_layer_offset(s32);
extern void gs_ot_set_mode(u8, f32);
extern void gs_ot_add_copy(u32, s32);
extern void render_flush_dirty_state(void);
extern void prim_draw(s32, void *, void *, void *, s32);

/* Global data references */
extern u8 *g_render_state;
extern u8 *g_prim_ctx;
extern f32 *D_001F2044;
extern u32 D_001F22B8;
extern u8 *D_001F28FC;
extern s32 *D_001F2B1C;

extern f32 D_0022D780[];
extern f32 D_00233780[];
extern f32 D_00239780[];
extern f32 D_0023F780[];

void ui_draw_wave_background(s32 param_1) {
    f32 f21;
    f32 f20;
    f32 fVar1;
    f32 fVar2;
    f32 fVar3;
    f32 fVar4;
    f32 fVar5;
    s32 s0;
    s32 s1;
    u8 *gridPtr;
    u32 uVar1;
    s64 lVar;
    u64 packed;
    s32 stackBuf[16] __attribute__((aligned(16))); /* read by lqc2 in func_0016FD80 */

    f21 = (f32)param_1 / 2048.0f;

    if (D_001F2B1C == NULL) {
        return;
    }

    if (f21 < 0.0f) {
        f21 = 0.0f;
    } else if (f21 > 1.0f) {
        f21 = 1.0f;
    }

    gs_ot_set_layer_offset(0);
    gs_ot_select_layer(0);
    gs_ot_set_mode(1, 0.0f);

    *(u64 *)(g_render_state + 0x590) = 0x18;
    *(u8 *)(g_render_state + 0x5a0) &= 0xfe;
    *(u64 *)(g_render_state + 0x600) |= 0x20000;

    *(u64 *)(g_render_state + 0x320) = 0xffffffc000000060ULL;
    *(u64 *)(g_render_state + 0x330) |= 0x4000;

    packed = ((u64)D_001F2B1C[6] << 30) |
             ((u64)D_001F2B1C[5] << 26) |
             ((u64)D_001F2B1C[1] << 20) |
             ((u64)D_001F2B1C[4] << 14) |
             ((u64)D_001F2B1C[0]) |
             0x8000000400000000ULL;

    *(u64 *)(g_render_state + 0x310) = packed;
    *(u64 *)(g_render_state + 0x2f0) = 5;
    *(u32 *)(g_render_state + 0x338) = 2;
    *(u64 *)(g_render_state + 0x330) |= 0x10000;

    *(u64 *)(g_render_state + 0x340 + 0x90) = packed;
    *(u64 *)(g_render_state + 0x340 + 0x70) = 5;
    *(u32 *)(g_render_state + 0x340 + 0xb8) = 2;
    *(u64 *)(g_render_state + 0x340 + 0xb0) |= 0x10000;

    render_flush_dirty_state();

    if (*(s32 *)(g_render_state + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(g_render_state + 0x574), *(s32 *)((u8 *)(g_render_state) + 0x608));
        *(s32 *)(g_render_state + 0x610) += *(s32 *)(g_render_state + 0x608);
        *(s32 *)(g_render_state + 0x574) = *(s32 *)(g_render_state + 0x570) +
                                      *(s32 *)(g_render_state + 0x614) * 160000 +
                                      *(s32 *)(g_render_state + 0x610) * 16;
        *(s32 *)(g_render_state + 0x608) = 0;
    }

    *(f32 *)(g_prim_ctx + 0xc0) = 0.5f;
    *(f32 *)(g_prim_ctx + 0xc4) = 0.5f;
    *(f32 *)(g_prim_ctx + 0xc8) = 0.5f;
    *(f32 *)(g_prim_ctx + 0xcc) = 1.0f;
    *(s32 *)(g_prim_ctx + 0x90) = 0;

    if (D_001F28FC == NULL || *(s32 *)(D_001F28FC + 0x10) < 0 ||
        (gridPtr = *(u8 **)(D_001F28FC + *(s32 *)(D_001F28FC + 0x10) * 4 + 0x164)) == NULL) {
        
        stackBuf[0] = 0;
        stackBuf[1] = 0;
        *(f32 *)&stackBuf[2] = 1.0f - f21;
        stackBuf[3] = 0x3f800000;
        stackBuf[4] = 0x3f800000;
        stackBuf[5] = 0x3f800000;
        *(f32 *)&stackBuf[6] = 1.0f - f21;
        stackBuf[7] = 0x3f800000;

        stackBuf[8] = 0;
        stackBuf[9] = 0;
        stackBuf[10] = 0;
        stackBuf[11] = 0x3f800000;
        *(f32 *)&stackBuf[12] = *(f32 *)&D_001F2B1C[7];
        *(f32 *)&stackBuf[13] = *(f32 *)&D_001F2B1C[8];
        stackBuf[14] = 0;
        stackBuf[15] = 0x3f800000;

        prim_draw(6, &stackBuf[0], NULL, &stackBuf[8], 2);
    } else {
        uVar1 = D_001F22B8;

        for (s1 = 1; s1 < 16; s1++) {
            for (s0 = 1; s0 < 16; s0++) {
                f20 = ((f32)gridPtr[(s1 << 5) + (s0 << 1)] +
                       (f32)gridPtr[(s1 << 5) + (s0 << 1) + 1] +
                       (f32)gridPtr[(s1 << 5) + (s0 << 1) + 32] +
                       (f32)gridPtr[(s1 << 5) + (s0 << 1) + 33]) / 1020.0f;

                if (f20 < 0.8f) {
                    f20 = 0.0f;
                }

                /* original: $v0 of this multiply feeds the daddu for func_0011D658's argument */
                lVar = __divdi3((s64)(s32)uVar1, 0x14);
                fVar1 = __floatdisf(lVar + (s64)(s1 * 15 * 3));

                D_0023F780[(s0 * 34) + (s1 * 2)] =
                    f20 * (0.01f * D_001F2044[(s32)(fVar1 * 0.017453292f * 2607.5945f) & 0x3fff]);   /* orig: 0.01*table first, then *f20 */

                D_0023F780[(s0 * 34) + (s1 * 2) + 1] =
                    1.0f + f20 * (D_0023F780[(s0 * 34) + (s1 * 2)] * 20.0f);
            }
        }

        for (s1 = 0; s1 < 16; s1++) {
            for (s0 = 0; s0 < 16; s0++) {
                s32 idxTex = (s0 * 384) + (s1 * 24);
                s32 idxPos = (s0 * 384) + (s1 * 24);
                s32 idxCol = (s0 * 384) + (s1 * 24);
                s32 idxG   = (s0 * 34) + (s1 * 2);

                fVar1 = (f32)s0 * 0.0625f;
                fVar2 = (f32)s1 * 0.0625f;
                fVar3 = (f32)(s0 + 1) * 0.0625f;
                fVar4 = (f32)(s1 + 1) * 0.0625f;
                fVar5 = 1.0f - f21;

                D_00239780[idxTex + 0] = fVar1;
                D_00239780[idxTex + 1] = fVar2;
                D_00239780[idxTex + 2] = fVar5;

                D_00239780[idxTex + 4] = fVar3;
                D_00239780[idxTex + 5] = fVar2;
                D_00239780[idxTex + 6] = fVar5;

                D_00239780[idxTex + 8] = fVar1;
                D_00239780[idxTex + 9] = fVar4;
                D_00239780[idxTex + 10] = fVar5;

                D_00239780[idxTex + 12] = fVar3;
                D_00239780[idxTex + 13] = fVar4;
                D_00239780[idxTex + 14] = fVar5;

                D_00239780[idxTex + 16] = fVar1;
                D_00239780[idxTex + 17] = fVar4;
                D_00239780[idxTex + 18] = fVar5;

                D_00239780[idxTex + 20] = fVar3;
                D_00239780[idxTex + 21] = fVar2;
                D_00239780[idxTex + 22] = fVar5;

                D_0022D780[idxPos + 0] = fVar1 * *(f32 *)&D_001F2B1C[7];
                D_0022D780[idxPos + 1] = (fVar2 * *(f32 *)&D_001F2B1C[8]) + D_0023F780[idxG + 0];

                D_0022D780[idxPos + 4] = fVar3 * *(f32 *)&D_001F2B1C[7];
                D_0022D780[idxPos + 5] = (fVar2 * *(f32 *)&D_001F2B1C[8]) + D_0023F780[idxG + 34];

                D_0022D780[idxPos + 8] = fVar1 * *(f32 *)&D_001F2B1C[7];
                D_0022D780[idxPos + 9] = (fVar4 * *(f32 *)&D_001F2B1C[8]) + D_0023F780[idxG + 2];

                D_0022D780[idxPos + 12] = fVar3 * *(f32 *)&D_001F2B1C[7];
                D_0022D780[idxPos + 13] = (fVar4 * *(f32 *)&D_001F2B1C[8]) + D_0023F780[idxG + 36];

                D_0022D780[idxPos + 16] = fVar1 * *(f32 *)&D_001F2B1C[7];
                D_0022D780[idxPos + 17] = (fVar4 * *(f32 *)&D_001F2B1C[8]) + D_0023F780[idxG + 2];

                D_0022D780[idxPos + 20] = fVar3 * *(f32 *)&D_001F2B1C[7];
                D_0022D780[idxPos + 21] = (fVar2 * *(f32 *)&D_001F2B1C[8]) + D_0023F780[idxG + 34];

                D_00233780[idxCol + 0] = D_0023F780[idxG + 1] * 0.5f;
                D_00233780[idxCol + 1] = D_0023F780[idxG + 1] * 0.5f;
                D_00233780[idxCol + 2] = D_0023F780[idxG + 1] * 0.5f;

                D_00233780[idxCol + 4] = D_0023F780[idxG + 35] * 0.5f;
                D_00233780[idxCol + 5] = D_0023F780[idxG + 35] * 0.5f;
                D_00233780[idxCol + 6] = D_0023F780[idxG + 35] * 0.5f;

                D_00233780[idxCol + 8] = D_0023F780[idxG + 3] * 0.5f;
                D_00233780[idxCol + 9] = D_0023F780[idxG + 3] * 0.5f;
                D_00233780[idxCol + 10] = D_0023F780[idxG + 3] * 0.5f;

                D_00233780[idxCol + 12] = D_0023F780[idxG + 37] * 0.5f;
                D_00233780[idxCol + 13] = D_0023F780[idxG + 37] * 0.5f;
                D_00233780[idxCol + 14] = D_0023F780[idxG + 37] * 0.5f;

                D_00233780[idxCol + 16] = D_0023F780[idxG + 3] * 0.5f;
                D_00233780[idxCol + 17] = D_0023F780[idxG + 3] * 0.5f;
                D_00233780[idxCol + 18] = D_0023F780[idxG + 3] * 0.5f;

                D_00233780[idxCol + 20] = D_0023F780[idxG + 35] * 0.5f;
                D_00233780[idxCol + 21] = D_0023F780[idxG + 35] * 0.5f;
                D_00233780[idxCol + 22] = D_0023F780[idxG + 35] * 0.5f;
            }
        }

        prim_draw(3, D_00239780, D_00233780, D_0022D780, 0x600);
    }
}
