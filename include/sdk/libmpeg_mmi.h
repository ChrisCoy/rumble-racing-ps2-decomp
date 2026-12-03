#ifndef PS2_SDK_LIBMPEG_MMI_H
#define PS2_SDK_LIBMPEG_MMI_H

/*
 * R5900 128-bit MMI SIMD kernels for PS2 SDK libmpeg motion compensation
 * (_rix_000.._rix_111 luma, _ri0_000.._ri0_111 chroma) and reference-image
 * clamping/packing (_copyAddRefImage, _copyRefImage).
 *
 * The original Sony libmpeg.a implements these 18 hot kernels in hand-written
 * R5900 MMI assembly (16 pixels/row in ~6-35 insns). Scalar C runs 13x-31x
 * slower per macroblock, causing FMV playback to miss VSync and desync from
 * IOP/SPU2 audio.
 *
 * Register discipline: every MMI asm block uses ONLY caller-saved GPRs
 * ($8-$t9, $2, $v1) so GCC never spills/corrupts the upper 64 bits of
 * callee-saved registers ($s0-$s7).
 */

#include "ps2types.h"

typedef struct {
    u8 *dst;
    u32 dx;
    s32 count1;
    s32 count2;
    u32 stride;
    u8 *src1;
    u8 *src2;
    u8 *dst2;
} LibmpegMcCtx;

static inline void libmpeg_mmi_load_luma_row(u16 out[16], const u8 *s1, const u8 *s2, u32 dx, s32 horiz)
{
    if (!horiz) {
        __asm__ volatile(
            "lq $8, 0(%[s1])\n\t"
            "lq $9, 0(%[s2])\n\t"
            "mtsab %[dx], 0\n\t"
            "qfsrv $10, $9, $8\n\t"
            "pextlb $8, $0, $10\n\t"
            "pextub $9, $0, $10\n\t"
            "sq $8, 0(%[out])\n\t"
            "sq $9, 16(%[out])\n\t"
            :
            : [out] "r"(out), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
            : "$8", "$9", "$10", "memory"
        );
    } else {
        __asm__ volatile(
            "li $12, 1\n\t"
            "lq $8, 0(%[s1])\n\t"
            "lq $9, 0(%[s2])\n\t"
            "mtsab %[dx], 0\n\t"
            "qfsrv $10, $9, $8\n\t"
            "qfsrv $11, $8, $9\n\t"
            "pextlb $8, $0, $10\n\t"
            "pextub $9, $0, $10\n\t"
            "mtsab $12, 0\n\t"
            "qfsrv $11, $11, $10\n\t"
            "pextlb $10, $0, $11\n\t"
            "pextub $11, $0, $11\n\t"
            "paddh $8, $8, $10\n\t"
            "paddh $9, $9, $11\n\t"
            "sq $8, 0(%[out])\n\t"
            "sq $9, 16(%[out])\n\t"
            :
            : [out] "r"(out), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
            : "$8", "$9", "$10", "$11", "$12", "memory"
        );
    }
}

static inline void libmpeg_mmi_store_luma_row(u8 *dst, u16 prev[16], const u8 *s1, const u8 *s2, u32 dx,
                                              s32 avg, s32 vert, s32 horiz)
{
    /* Load current row (16 x u16, already summed horizontally if horiz=1) into $8/$9,
     * optionally blend with prev[16], round/shift, optionally average with dst, and store. */
    if (!vert) {
        if (!horiz) {
            if (!avg) {
                __asm__ volatile(
                    "lq $8, 0(%[s1])\n\t"
                    "lq $9, 0(%[s2])\n\t"
                    "mtsab %[dx], 0\n\t"
                    "qfsrv $10, $9, $8\n\t"
                    "pextlb $8, $0, $10\n\t"
                    "pextub $9, $0, $10\n\t"
                    "sq $8, 0(%[dst])\n\t"
                    "sq $9, 16(%[dst])\n\t"
                    :
                    : [dst] "r"(dst), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
                    : "$8", "$9", "$10", "memory"
                );
            } else {
                __asm__ volatile(
                    "lq $8, 0(%[s1])\n\t"
                    "lq $9, 0(%[s2])\n\t"
                    "mtsab %[dx], 0\n\t"
                    "qfsrv $10, $9, $8\n\t"
                    "pextlb $8, $0, $10\n\t"
                    "pextub $9, $0, $10\n\t"
                    "lq $10, 0(%[dst])\n\t"
                    "lq $11, 16(%[dst])\n\t"
                    "paddh $8, $8, $10\n\t"
                    "paddh $9, $9, $11\n\t"
                    "pcgth $10, $8, $0\n\t"
                    "psrlh $10, $10, 15\n\t"
                    "paddh $8, $8, $10\n\t"
                    "psrlh $8, $8, 1\n\t"
                    "pcgth $11, $9, $0\n\t"
                    "psrlh $11, $11, 15\n\t"
                    "paddh $9, $9, $11\n\t"
                    "psrlh $9, $9, 1\n\t"
                    "sq $8, 0(%[dst])\n\t"
                    "sq $9, 16(%[dst])\n\t"
                    :
                    : [dst] "r"(dst), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
                    : "$8", "$9", "$10", "$11", "memory"
                );
            }
        } else {
            if (!avg) {
                __asm__ volatile(
                    "pnor $13, $0, $0\n\t"
                    "psrlh $13, $13, 15\n\t"
                    "li $12, 1\n\t"
                    "lq $8, 0(%[s1])\n\t"
                    "lq $9, 0(%[s2])\n\t"
                    "mtsab %[dx], 0\n\t"
                    "qfsrv $10, $9, $8\n\t"
                    "qfsrv $11, $8, $9\n\t"
                    "pextlb $8, $0, $10\n\t"
                    "pextub $9, $0, $10\n\t"
                    "mtsab $12, 0\n\t"
                    "qfsrv $11, $11, $10\n\t"
                    "pextlb $10, $0, $11\n\t"
                    "pextub $11, $0, $11\n\t"
                    "paddh $8, $8, $10\n\t"
                    "paddh $9, $9, $11\n\t"
                    "paddh $8, $8, $13\n\t"
                    "paddh $9, $9, $13\n\t"
                    "psrlh $8, $8, 1\n\t"
                    "psrlh $9, $9, 1\n\t"
                    "sq $8, 0(%[dst])\n\t"
                    "sq $9, 16(%[dst])\n\t"
                    :
                    : [dst] "r"(dst), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
                    : "$8", "$9", "$10", "$11", "$12", "$13", "memory"
                );
            } else {
                __asm__ volatile(
                    "pnor $13, $0, $0\n\t"
                    "psrlh $13, $13, 15\n\t"
                    "li $12, 1\n\t"
                    "lq $8, 0(%[s1])\n\t"
                    "lq $9, 0(%[s2])\n\t"
                    "mtsab %[dx], 0\n\t"
                    "qfsrv $10, $9, $8\n\t"
                    "qfsrv $11, $8, $9\n\t"
                    "pextlb $8, $0, $10\n\t"
                    "pextub $9, $0, $10\n\t"
                    "mtsab $12, 0\n\t"
                    "qfsrv $11, $11, $10\n\t"
                    "pextlb $10, $0, $11\n\t"
                    "pextub $11, $0, $11\n\t"
                    "paddh $8, $8, $10\n\t"
                    "paddh $9, $9, $11\n\t"
                    "paddh $8, $8, $13\n\t"
                    "paddh $9, $9, $13\n\t"
                    "psrlh $8, $8, 1\n\t"
                    "psrlh $9, $9, 1\n\t"
                    "lq $10, 0(%[dst])\n\t"
                    "lq $11, 16(%[dst])\n\t"
                    "paddh $8, $8, $10\n\t"
                    "paddh $9, $9, $11\n\t"
                    "pcgth $10, $8, $0\n\t"
                    "psrlh $10, $10, 15\n\t"
                    "paddh $8, $8, $10\n\t"
                    "psrlh $8, $8, 1\n\t"
                    "pcgth $11, $9, $0\n\t"
                    "psrlh $11, $11, 15\n\t"
                    "paddh $9, $9, $11\n\t"
                    "psrlh $9, $9, 1\n\t"
                    "sq $8, 0(%[dst])\n\t"
                    "sq $9, 16(%[dst])\n\t"
                    :
                    : [dst] "r"(dst), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
                    : "$8", "$9", "$10", "$11", "$12", "$13", "memory"
                );
            }
        }
    } else {
        /* vert == 1: load cur, save cur -> prev, blend with old prev, round & shift, optionally avg with dst */
        if (!horiz) {
            if (!avg) {
                __asm__ volatile(
                    "pnor $13, $0, $0\n\t"
                    "psrlh $13, $13, 15\n\t"
                    "lq $8, 0(%[s1])\n\t"
                    "lq $9, 0(%[s2])\n\t"
                    "mtsab %[dx], 0\n\t"
                    "qfsrv $10, $9, $8\n\t"
                    "pextlb $8, $0, $10\n\t"
                    "pextub $9, $0, $10\n\t"
                    "lq $10, 0(%[prev])\n\t"
                    "lq $11, 16(%[prev])\n\t"
                    "sq $8, 0(%[prev])\n\t"
                    "sq $9, 16(%[prev])\n\t"
                    "paddh $8, $8, $10\n\t"
                    "paddh $9, $9, $11\n\t"
                    "paddh $8, $8, $13\n\t"
                    "paddh $9, $9, $13\n\t"
                    "psrlh $8, $8, 1\n\t"
                    "psrlh $9, $9, 1\n\t"
                    "sq $8, 0(%[dst])\n\t"
                    "sq $9, 16(%[dst])\n\t"
                    :
                    : [dst] "r"(dst), [prev] "r"(prev), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
                    : "$8", "$9", "$10", "$11", "$13", "memory"
                );
            } else {
                __asm__ volatile(
                    "pnor $13, $0, $0\n\t"
                    "psrlh $13, $13, 15\n\t"
                    "lq $8, 0(%[s1])\n\t"
                    "lq $9, 0(%[s2])\n\t"
                    "mtsab %[dx], 0\n\t"
                    "qfsrv $10, $9, $8\n\t"
                    "pextlb $8, $0, $10\n\t"
                    "pextub $9, $0, $10\n\t"
                    "lq $10, 0(%[prev])\n\t"
                    "lq $11, 16(%[prev])\n\t"
                    "sq $8, 0(%[prev])\n\t"
                    "sq $9, 16(%[prev])\n\t"
                    "paddh $8, $8, $10\n\t"
                    "paddh $9, $9, $11\n\t"
                    "paddh $8, $8, $13\n\t"
                    "paddh $9, $9, $13\n\t"
                    "psrlh $8, $8, 1\n\t"
                    "psrlh $9, $9, 1\n\t"
                    "lq $10, 0(%[dst])\n\t"
                    "lq $11, 16(%[dst])\n\t"
                    "paddh $8, $8, $10\n\t"
                    "paddh $9, $9, $11\n\t"
                    "pcgth $10, $8, $0\n\t"
                    "psrlh $10, $10, 15\n\t"
                    "paddh $8, $8, $10\n\t"
                    "psrlh $8, $8, 1\n\t"
                    "pcgth $11, $9, $0\n\t"
                    "psrlh $11, $11, 15\n\t"
                    "paddh $9, $9, $11\n\t"
                    "psrlh $9, $9, 1\n\t"
                    "sq $8, 0(%[dst])\n\t"
                    "sq $9, 16(%[dst])\n\t"
                    :
                    : [dst] "r"(dst), [prev] "r"(prev), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
                    : "$8", "$9", "$10", "$11", "$13", "memory"
                );
            }
        } else {
            if (!avg) {
                __asm__ volatile(
                    "pnor $13, $0, $0\n\t"
                    "psrlh $13, $13, 15\n\t"
                    "psllh $13, $13, 1\n\t"
                    "li $12, 1\n\t"
                    "lq $8, 0(%[s1])\n\t"
                    "lq $9, 0(%[s2])\n\t"
                    "mtsab %[dx], 0\n\t"
                    "qfsrv $10, $9, $8\n\t"
                    "qfsrv $11, $8, $9\n\t"
                    "pextlb $8, $0, $10\n\t"
                    "pextub $9, $0, $10\n\t"
                    "mtsab $12, 0\n\t"
                    "qfsrv $11, $11, $10\n\t"
                    "pextlb $10, $0, $11\n\t"
                    "pextub $11, $0, $11\n\t"
                    "paddh $8, $8, $10\n\t"
                    "paddh $9, $9, $11\n\t"
                    "lq $10, 0(%[prev])\n\t"
                    "lq $11, 16(%[prev])\n\t"
                    "sq $8, 0(%[prev])\n\t"
                    "sq $9, 16(%[prev])\n\t"
                    "paddh $8, $8, $10\n\t"
                    "paddh $9, $9, $11\n\t"
                    "paddh $8, $8, $13\n\t"
                    "paddh $9, $9, $13\n\t"
                    "psrlh $8, $8, 2\n\t"
                    "psrlh $9, $9, 2\n\t"
                    "sq $8, 0(%[dst])\n\t"
                    "sq $9, 16(%[dst])\n\t"
                    :
                    : [dst] "r"(dst), [prev] "r"(prev), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
                    : "$8", "$9", "$10", "$11", "$12", "$13", "memory"
                );
            } else {
                __asm__ volatile(
                    "pnor $13, $0, $0\n\t"
                    "psrlh $13, $13, 15\n\t"
                    "psllh $13, $13, 1\n\t"
                    "li $12, 1\n\t"
                    "lq $8, 0(%[s1])\n\t"
                    "lq $9, 0(%[s2])\n\t"
                    "mtsab %[dx], 0\n\t"
                    "qfsrv $10, $9, $8\n\t"
                    "qfsrv $11, $8, $9\n\t"
                    "pextlb $8, $0, $10\n\t"
                    "pextub $9, $0, $10\n\t"
                    "mtsab $12, 0\n\t"
                    "qfsrv $11, $11, $10\n\t"
                    "pextlb $10, $0, $11\n\t"
                    "pextub $11, $0, $11\n\t"
                    "paddh $8, $8, $10\n\t"
                    "paddh $9, $9, $11\n\t"
                    "lq $10, 0(%[prev])\n\t"
                    "lq $11, 16(%[prev])\n\t"
                    "sq $8, 0(%[prev])\n\t"
                    "sq $9, 16(%[prev])\n\t"
                    "paddh $8, $8, $10\n\t"
                    "paddh $9, $9, $11\n\t"
                    "paddh $8, $8, $13\n\t"
                    "paddh $9, $9, $13\n\t"
                    "psrlh $8, $8, 2\n\t"
                    "psrlh $9, $9, 2\n\t"
                    "lq $10, 0(%[dst])\n\t"
                    "lq $11, 16(%[dst])\n\t"
                    "paddh $8, $8, $10\n\t"
                    "paddh $9, $9, $11\n\t"
                    "pcgth $10, $8, $0\n\t"
                    "psrlh $10, $10, 15\n\t"
                    "paddh $8, $8, $10\n\t"
                    "psrlh $8, $8, 1\n\t"
                    "pcgth $11, $9, $0\n\t"
                    "psrlh $11, $11, 15\n\t"
                    "paddh $9, $9, $11\n\t"
                    "psrlh $9, $9, 1\n\t"
                    "sq $8, 0(%[dst])\n\t"
                    "sq $9, 16(%[dst])\n\t"
                    :
                    : [dst] "r"(dst), [prev] "r"(prev), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
                    : "$8", "$9", "$10", "$11", "$12", "$13", "memory"
                );
            }
        }
    }
}

static inline void libmpeg_mc_luma(LibmpegMcCtx *ctx, s32 avg, s32 vert, s32 horiz)
{
    u8 *dst = ctx->dst;
    u32 dx = ctx->dx & 15u;
    u32 stride = ctx->stride;
    u32 dst_step = stride << 1;
    const u8 *s1 = ctx->src1;
    const u8 *s2 = ctx->src2;
    u16 prev[16] __attribute__((aligned(16)));
    s32 strip;

    if (vert) {
        libmpeg_mmi_load_luma_row(prev, s1, s2, dx, horiz);
    }

    for (strip = 0; strip < 2; strip++) {
        s32 cnt = (strip == 0) ? ctx->count1 : ctx->count2;
        if (strip == 1) {
            s1 += 0x80;
            s2 += 0x80;
            if (cnt == 0) break;
        }
        if (cnt <= 0) {
            if (strip == 0 && ctx->count2 == 0) break;
            continue;
        }
        while (cnt-- > 0) {
            if (vert) {
                s1 += stride;
                s2 += stride;
            }
            libmpeg_mmi_store_luma_row(dst, prev, s1, s2, dx, avg, vert, horiz);
            if (!vert) {
                s1 += stride;
                s2 += stride;
            }
            dst += dst_step;
        }
    }
}

static inline void libmpeg_mmi_load_chroma_row(u16 out[8], const u8 *s1, const u8 *s2, u32 dx, s32 horiz)
{
    if (!horiz) {
        __asm__ volatile(
            "ld $8, 0(%[s1])\n\t"
            "ld $9, 0(%[s2])\n\t"
            "pcpyld $8, $9, $8\n\t"
            "mtsab %[dx], 0\n\t"
            "qfsrv $8, $8, $8\n\t"
            "pextlb $9, $0, $8\n\t"
            "sq $9, 0(%[out])\n\t"
            :
            : [out] "r"(out), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
            : "$8", "$9", "memory"
        );
    } else {
        __asm__ volatile(
            "li $12, 1\n\t"
            "ld $8, 0(%[s1])\n\t"
            "ld $9, 0(%[s2])\n\t"
            "pcpyld $8, $9, $8\n\t"
            "mtsab %[dx], 0\n\t"
            "qfsrv $8, $8, $8\n\t"
            "pextlb $9, $0, $8\n\t"
            "mtsab $12, 0\n\t"
            "qfsrv $10, $0, $8\n\t"
            "pextlb $8, $0, $10\n\t"
            "paddh $9, $9, $8\n\t"
            "sq $9, 0(%[out])\n\t"
            :
            : [out] "r"(out), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
            : "$8", "$9", "$10", "$12", "memory"
        );
    }
}

static inline void libmpeg_mmi_store_chroma_row(u8 *dst, u16 prev[8], const u8 *s1, const u8 *s2, u32 dx,
                                                s32 avg, s32 vert, s32 horiz)
{
    if (!vert) {
        if (!horiz) {
            if (!avg) {
                __asm__ volatile(
                    "ld $8, 0(%[s1])\n\t"
                    "ld $9, 0(%[s2])\n\t"
                    "pcpyld $8, $9, $8\n\t"
                    "mtsab %[dx], 0\n\t"
                    "qfsrv $8, $8, $8\n\t"
                    "pextlb $9, $0, $8\n\t"
                    "sq $9, 0(%[dst])\n\t"
                    :
                    : [dst] "r"(dst), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
                    : "$8", "$9", "memory"
                );
            } else {
                __asm__ volatile(
                    "ld $8, 0(%[s1])\n\t"
                    "ld $9, 0(%[s2])\n\t"
                    "pcpyld $8, $9, $8\n\t"
                    "mtsab %[dx], 0\n\t"
                    "qfsrv $8, $8, $8\n\t"
                    "pextlb $9, $0, $8\n\t"
                    "lq $8, 0(%[dst])\n\t"
                    "paddh $9, $9, $8\n\t"
                    "pcgth $8, $9, $0\n\t"
                    "psrlh $8, $8, 15\n\t"
                    "paddh $9, $9, $8\n\t"
                    "psrlh $9, $9, 1\n\t"
                    "sq $9, 0(%[dst])\n\t"
                    :
                    : [dst] "r"(dst), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
                    : "$8", "$9", "memory"
                );
            }
        } else {
            if (!avg) {
                __asm__ volatile(
                    "pnor $13, $0, $0\n\t"
                    "psrlh $13, $13, 15\n\t"
                    "li $12, 1\n\t"
                    "ld $8, 0(%[s1])\n\t"
                    "ld $9, 0(%[s2])\n\t"
                    "pcpyld $8, $9, $8\n\t"
                    "mtsab %[dx], 0\n\t"
                    "qfsrv $8, $8, $8\n\t"
                    "pextlb $9, $0, $8\n\t"
                    "mtsab $12, 0\n\t"
                    "qfsrv $10, $0, $8\n\t"
                    "pextlb $8, $0, $10\n\t"
                    "paddh $9, $9, $8\n\t"
                    "paddh $9, $9, $13\n\t"
                    "psrlh $9, $9, 1\n\t"
                    "sq $9, 0(%[dst])\n\t"
                    :
                    : [dst] "r"(dst), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
                    : "$8", "$9", "$10", "$12", "$13", "memory"
                );
            } else {
                __asm__ volatile(
                    "pnor $13, $0, $0\n\t"
                    "psrlh $13, $13, 15\n\t"
                    "li $12, 1\n\t"
                    "ld $8, 0(%[s1])\n\t"
                    "ld $9, 0(%[s2])\n\t"
                    "pcpyld $8, $9, $8\n\t"
                    "mtsab %[dx], 0\n\t"
                    "qfsrv $8, $8, $8\n\t"
                    "pextlb $9, $0, $8\n\t"
                    "mtsab $12, 0\n\t"
                    "qfsrv $10, $0, $8\n\t"
                    "pextlb $8, $0, $10\n\t"
                    "paddh $9, $9, $8\n\t"
                    "paddh $9, $9, $13\n\t"
                    "psrlh $9, $9, 1\n\t"
                    "lq $8, 0(%[dst])\n\t"
                    "paddh $9, $9, $8\n\t"
                    "pcgth $8, $9, $0\n\t"
                    "psrlh $8, $8, 15\n\t"
                    "paddh $9, $9, $8\n\t"
                    "psrlh $9, $9, 1\n\t"
                    "sq $9, 0(%[dst])\n\t"
                    :
                    : [dst] "r"(dst), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
                    : "$8", "$9", "$10", "$12", "$13", "memory"
                );
            }
        }
    } else {
        if (!horiz) {
            if (!avg) {
                __asm__ volatile(
                    "pnor $13, $0, $0\n\t"
                    "psrlh $13, $13, 15\n\t"
                    "ld $8, 0(%[s1])\n\t"
                    "ld $9, 0(%[s2])\n\t"
                    "pcpyld $8, $9, $8\n\t"
                    "mtsab %[dx], 0\n\t"
                    "qfsrv $8, $8, $8\n\t"
                    "pextlb $9, $0, $8\n\t"
                    "lq $10, 0(%[prev])\n\t"
                    "sq $9, 0(%[prev])\n\t"
                    "paddh $9, $9, $10\n\t"
                    "paddh $9, $9, $13\n\t"
                    "psrlh $9, $9, 1\n\t"
                    "sq $9, 0(%[dst])\n\t"
                    :
                    : [dst] "r"(dst), [prev] "r"(prev), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
                    : "$8", "$9", "$10", "$13", "memory"
                );
            } else {
                __asm__ volatile(
                    "pnor $13, $0, $0\n\t"
                    "psrlh $13, $13, 15\n\t"
                    "ld $8, 0(%[s1])\n\t"
                    "ld $9, 0(%[s2])\n\t"
                    "pcpyld $8, $9, $8\n\t"
                    "mtsab %[dx], 0\n\t"
                    "qfsrv $8, $8, $8\n\t"
                    "pextlb $9, $0, $8\n\t"
                    "lq $10, 0(%[prev])\n\t"
                    "sq $9, 0(%[prev])\n\t"
                    "paddh $9, $9, $10\n\t"
                    "paddh $9, $9, $13\n\t"
                    "psrlh $9, $9, 1\n\t"
                    "lq $8, 0(%[dst])\n\t"
                    "paddh $9, $9, $8\n\t"
                    "pcgth $8, $9, $0\n\t"
                    "psrlh $8, $8, 15\n\t"
                    "paddh $9, $9, $8\n\t"
                    "psrlh $9, $9, 1\n\t"
                    "sq $9, 0(%[dst])\n\t"
                    :
                    : [dst] "r"(dst), [prev] "r"(prev), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
                    : "$8", "$9", "$10", "$13", "memory"
                );
            }
        } else {
            if (!avg) {
                __asm__ volatile(
                    "pnor $13, $0, $0\n\t"
                    "psrlh $13, $13, 15\n\t"
                    "psllh $13, $13, 1\n\t"
                    "li $12, 1\n\t"
                    "ld $8, 0(%[s1])\n\t"
                    "ld $9, 0(%[s2])\n\t"
                    "pcpyld $8, $9, $8\n\t"
                    "mtsab %[dx], 0\n\t"
                    "qfsrv $8, $8, $8\n\t"
                    "pextlb $9, $0, $8\n\t"
                    "mtsab $12, 0\n\t"
                    "qfsrv $10, $0, $8\n\t"
                    "pextlb $8, $0, $10\n\t"
                    "paddh $9, $9, $8\n\t"
                    "lq $10, 0(%[prev])\n\t"
                    "sq $9, 0(%[prev])\n\t"
                    "paddh $9, $9, $10\n\t"
                    "paddh $9, $9, $13\n\t"
                    "psrlh $9, $9, 2\n\t"
                    "sq $9, 0(%[dst])\n\t"
                    :
                    : [dst] "r"(dst), [prev] "r"(prev), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
                    : "$8", "$9", "$10", "$12", "$13", "memory"
                );
            } else {
                __asm__ volatile(
                    "pnor $13, $0, $0\n\t"
                    "psrlh $13, $13, 15\n\t"
                    "psllh $13, $13, 1\n\t"
                    "li $12, 1\n\t"
                    "ld $8, 0(%[s1])\n\t"
                    "ld $9, 0(%[s2])\n\t"
                    "pcpyld $8, $9, $8\n\t"
                    "mtsab %[dx], 0\n\t"
                    "qfsrv $8, $8, $8\n\t"
                    "pextlb $9, $0, $8\n\t"
                    "mtsab $12, 0\n\t"
                    "qfsrv $10, $0, $8\n\t"
                    "pextlb $8, $0, $10\n\t"
                    "paddh $9, $9, $8\n\t"
                    "lq $10, 0(%[prev])\n\t"
                    "sq $9, 0(%[prev])\n\t"
                    "paddh $9, $9, $10\n\t"
                    "paddh $9, $9, $13\n\t"
                    "psrlh $9, $9, 2\n\t"
                    "lq $8, 0(%[dst])\n\t"
                    "paddh $9, $9, $8\n\t"
                    "pcgth $8, $9, $0\n\t"
                    "psrlh $8, $8, 15\n\t"
                    "paddh $9, $9, $8\n\t"
                    "psrlh $9, $9, 1\n\t"
                    "sq $9, 0(%[dst])\n\t"
                    :
                    : [dst] "r"(dst), [prev] "r"(prev), [s1] "r"(s1), [s2] "r"(s2), [dx] "r"(dx)
                    : "$8", "$9", "$10", "$12", "$13", "memory"
                );
            }
        }
    }
}

static inline void libmpeg_mc_chroma(LibmpegMcCtx *ctx, s32 avg, s32 vert, s32 horiz)
{
    u32 dx = ctx->dx & 7u;
    u32 stride = ctx->stride;
    u32 dst_step = stride << 1;
    s32 plane;

    for (plane = 0; plane < 2; plane++) {
        u8 *dst = ctx->dst + (plane ? 0x80 : 0);
        const u8 *s1 = ctx->src1 + (plane ? 0x40 : 0);
        const u8 *s2 = ctx->src2 + (plane ? 0x40 : 0);
        u16 prev[8] __attribute__((aligned(16)));
        s32 strip;

        if (vert) {
            libmpeg_mmi_load_chroma_row(prev, s1, s2, dx, horiz);
        }

        for (strip = 0; strip < 2; strip++) {
            s32 cnt = (strip == 0) ? ctx->count1 : ctx->count2;
            if (strip == 1) {
                s1 += 0x140;
                s2 += 0x140;
                if (cnt == 0) break;
            }
            if (cnt <= 0) {
                if (strip == 0 && ctx->count2 == 0) break;
                continue;
            }
            while (cnt-- > 0) {
                if (vert) {
                    s1 += stride;
                    s2 += stride;
                }
                libmpeg_mmi_store_chroma_row(dst, prev, s1, s2, dx, avg, vert, horiz);
                if (!vert) {
                    s1 += stride;
                    s2 += stride;
                }
                dst += dst_step;
            }
        }
    }
}

static inline void libmpeg_mmi_copy_add_ref_image(u8 *dst, const s16 *src1, const s16 *src2)
{
    static const u16 max255[8] __attribute__((aligned(16))) = {255, 255, 255, 255, 255, 255, 255, 255};
    s32 rows = 24;

    __asm__ volatile(
        "lq $11, 0(%[maxp])\n\t"
        "1:\n\t"
        "lq $8, 0(%[s1])\n\t"
        "lq $13, 0(%[s2])\n\t"
        "lq $9, 16(%[s1])\n\t"
        "lq $2, 16(%[s2])\n\t"
        "paddh $8, $8, $13\n\t"
        "paddh $9, $9, $2\n\t"
        "pminh $8, $8, $11\n\t"
        "pminh $9, $9, $11\n\t"
        "pmaxh $8, $8, $0\n\t"
        "pmaxh $9, $9, $0\n\t"
        "ppacb $10, $9, $8\n\t"
        "sq $10, 0(%[dst])\n\t"
        "addiu %[s1], %[s1], 32\n\t"
        "addiu %[s2], %[s2], 32\n\t"
        "addiu %[dst], %[dst], 16\n\t"
        "addiu %[rows], %[rows], -1\n\t"
        "bnez %[rows], 1b\n\t"
        : [dst] "+r"(dst), [s1] "+r"(src1), [s2] "+r"(src2), [rows] "+r"(rows)
        : [maxp] "r"(max255)
        : "$8", "$9", "$10", "$11", "$13", "$2", "memory"
    );
}

static inline void libmpeg_mmi_copy_ref_image(u8 *dst, const s16 *src)
{
    static const u16 max255[8] __attribute__((aligned(16))) = {255, 255, 255, 255, 255, 255, 255, 255};
    s32 rows = 24;

    __asm__ volatile(
        "lq $11, 0(%[maxp])\n\t"
        "1:\n\t"
        "lq $8, 0(%[src])\n\t"
        "lq $9, 16(%[src])\n\t"
        "pminh $8, $8, $11\n\t"
        "pminh $9, $9, $11\n\t"
        "pmaxh $8, $8, $0\n\t"
        "pmaxh $9, $9, $0\n\t"
        "ppacb $10, $9, $8\n\t"
        "sq $10, 0(%[dst])\n\t"
        "addiu %[src], %[src], 32\n\t"
        "addiu %[dst], %[dst], 16\n\t"
        "addiu %[rows], %[rows], -1\n\t"
        "bnez %[rows], 1b\n\t"
        : [dst] "+r"(dst), [src] "+r"(src), [rows] "+r"(rows)
        : [maxp] "r"(max255)
        : "$8", "$9", "$10", "$11", "memory"
    );
}

#endif /* PS2_SDK_LIBMPEG_MMI_H */
