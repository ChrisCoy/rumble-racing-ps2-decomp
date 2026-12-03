/* @orig func_0012DF70 0x0012DF70 */
#include "ps2types.h"
#include "engine/graphics/render.h"

/*
 * The packet is a run of 16-byte records written through `dest`. hdr_src (ctx + 0x4C0) is a 16-byte template whose last
 * word is replaced by the VIF code of the record about to be written. These macros expand to exactly the statements the
 * function repeated by hand: they only name the pattern.
 */
/* VIF FLUSHA header, emitted once before the first record */
#define VIF_FLUSHA_ONCE() \
    do { \
        if (!had_init) { \
            hdr_src[3] = 0x13000000; \
            dest[0] = hdr_src[0]; \
            dest[1] = hdr_src[1]; \
            dest[2] = hdr_src[2]; \
            dest[3] = hdr_src[3]; \
            dest += 4; \
            had_init = 1; \
        } \
    } while (0)
/* one header record carrying VIF code `word` (UNPACK V4-32 = 0x6C000000 | count << 16 | VU1 address) */
#define EMIT_HEADER(word) \
    hdr_src[3] = (word); \
    dest[0] = hdr_src[0]; \
    dest[1] = hdr_src[1]; \
    dest[2] = hdr_src[2]; \
    dest[3] = hdr_src[3]
/* append the 16-byte GS register entry at base + off (data word pair + register address) and count it */
#define PUSH_REG(off) \
    dest[0] = *(u32 *)(base + (off) + 0x0); \
    dest[1] = *(u32 *)(base + (off) + 0x4); \
    dest[2] = *(u32 *)(base + (off) + 0x8); \
    dest[3] = *(u32 *)(base + (off) + 0xc); \
    dest += 4; \
    count++
/* copy the 16-byte vector at ctx + off to dest[k .. k + 3] */
#define COPY_VEC(k, off) \
    dest[(k) + 0] = *(u32 *)(ctx + (off) + 0x0); \
    dest[(k) + 1] = *(u32 *)(ctx + (off) + 0x4); \
    dest[(k) + 2] = *(u32 *)(ctx + (off) + 0x8); \
    dest[(k) + 3] = *(u32 *)(ctx + (off) + 0xc)

/**
 * render_flush_dirty_state - turn the dirty state of the renderer into packets in the packet buffer.
 * `ctx` is g_render_state (read through its $gp slot, gp-0x7B50). The 64-bit dirty mask is at +0x600; the write position is
 * cursor (+0x574) + packet offset (+0x608) * 16.
 *
 * Part 1, VU1 constants: for every set bit a header with the VIF code is appended (a FLUSHA before the first record; UNPACK
 * V4-32 = 0x6C000000 | vector count << 16 | VU1 data address) followed by the vectors from the state. Bits 0..7 are 8 groups
 * of 4 vectors (stride 0x50, valid when the byte at +0x40 of the group is set, VU1 address from the table at gp-0x7C30); the
 * higher bits are single vectors or pairs at +0x4D0..+0x5FF going to fixed VU1 addresses (0x7A, 0x7E, 0x77, 0x78 ...) or to
 * gp-0x7C14-relative ones; bit 0x800 uploads the 12-vector block from render_load_matrix_block to VU1 address 0x0C.
 *
 * Part 2, GS registers (when a bit outside 0x200000 is set or either context mask at +0x330 / +0x3F0 is non-zero): reserves
 * a VIF record and a GIF tag, then appends the dirty GS register shadows as 16-byte entries (each a data / register-address
 * pair) from the state at 0x590.. and from the two drawing contexts (+0x330 / +0x3F0, stride 0xC0, registers at +0x280
 * of each, per-context dirty mask at +0xB0 which is cleared afterwards). The record becomes DIRECT(count + 1)
 * (0x50000000 | ...) and the GIF tag NLOOP = count with REGS = A+D (0xE).
 *
 * Finally the packet length in quadwords is stored at +0x608 and the dirty mask is cleared.
 * 77 callers: every draw path calls it before kicking geometry.
 * @orig func_0012DF70
 */

void render_flush_dirty_state(void)
{
    u8 *ctx = *(u8 * volatile *)(ps2_gp - 0x7b50); /* -0x7b50($gp) */
    u32 *dest;
    u64 flags;
    u32 *hdr_src;
    s32 had_init;
    s32 i;

    had_init = 0;
    dest = (u32 *)(*(s32 *)(ctx + 0x574) + (*(s32 *)(ctx + 0x608) << 4));
    flags = *(u64 *)(ctx + 0x600);
    hdr_src = (u32 *)(ctx + 0x4c0);

    if ((flags & 0xff) != 0) {
        s32 *pVal = (s32 *)(ps2_gp - 0x7c30);
        u8 *sub = ctx;

        for (i = 0; i < 8; i++) {
            if ((flags & (1ULL << i)) != 0) {
                VIF_FLUSHA_ONCE();

                if (*(u8 *)(sub + 0x40) != 0) {
                    EMIT_HEADER((*pVal << 2) | 0x6c040000);

                    for (s32 j = 0; j < 4; j++) {
                        u32 *src = (u32 *)(sub + j * 0x10);
                        dest[4 + j * 4 + 0] = src[0];
                        dest[4 + j * 4 + 1] = src[1];
                        dest[4 + j * 4 + 2] = src[2];
                        dest[4 + j * 4 + 3] = src[3];
                    }
                    dest += 20;
                }
            }
            sub += 0x50;
            pVal++;
        }
    }

    if ((flags & 0x7e60000000ULL) != 0) {
        if ((flags & 0x20000000ULL) != 0) {
            VIF_FLUSHA_ONCE();
            EMIT_HEADER((GP32(-0x7c14) << 2) + 1 | 0x6c010000);

            COPY_VEC(4, 0x4e0);
            dest += 8;
        }

        if ((flags & 0x40000000ULL) != 0) {
            VIF_FLUSHA_ONCE();
            EMIT_HEADER((GP32(-0x7c14) << 2) | 0x6c010000);

            COPY_VEC(4, 0x4f0);
            dest += 8;
        }

        if ((flags & 0x200000000ULL) != 0) {
            VIF_FLUSHA_ONCE();
            EMIT_HEADER(0x6c01007e);

            COPY_VEC(4, 0x500);
            dest += 8;
        }

        if ((flags & 0x400000000ULL) != 0) {
            VIF_FLUSHA_ONCE();
            EMIT_HEADER(0x6c01007e);

            COPY_VEC(4, 0x510);
            dest += 8;
        }

        if ((flags & 0x800000000ULL) != 0) {
            VIF_FLUSHA_ONCE();
            EMIT_HEADER(0x6c010077);

            COPY_VEC(4, 0x520);
            dest += 8;
        }

        if ((flags & 0x1000000000ULL) != 0) {
            VIF_FLUSHA_ONCE();
            EMIT_HEADER(0x6c020078);

            COPY_VEC(4, 0x530);

            COPY_VEC(8, 0x540);
            dest += 12;
        }

        if ((flags & 0x2000000000ULL) != 0) {
            VIF_FLUSHA_ONCE();
            EMIT_HEADER(0x6c010077);

            COPY_VEC(4, 0x550);
            dest += 8;
        }

        if ((flags & 0x4000000000ULL) != 0) {
            VIF_FLUSHA_ONCE();
            EMIT_HEADER(0x6c010078);

            COPY_VEC(4, 0x560);
            dest += 8;
        }
    }

    if ((flags & 0x100) != 0 || (flags & 0x200) != 0 || (flags & 0x80000000ULL) != 0) {
        s32 off1 = *(s32 *)(ctx + 0x588) << 4;
        s32 off2 = *(s32 *)(ctx + 0x58c) << 3;
        u8 *tbl = (u8 *)(ps2_gp - 0x7c10) + off1 + off2;
        u32 idx = ((flags & 0x80000000ULL) == 0) ? 1 : 0;
        u32 val = *(u32 *)(tbl + (idx & 0xff) * 4);

        had_init = 1;
        EMIT_HEADER((val >> 3) | 0x14000000);
        dest += 4;
    }

    if ((flags & RS_DIRTY_MATRIX_BLOCK) != 0) {
        VIF_FLUSHA_ONCE();

        EMIT_HEADER(0x6c0c000c);
        dest += 4;

        u8 *sub = ctx;
        for (i = 0; i < 6; i++) {
            u32 *src1 = (u32 *)(sub + 0x400);
            dest[0] = src1[0];
            dest[1] = src1[1];
            dest[2] = src1[2];
            dest[3] = src1[3];

            u32 *src2 = (u32 *)(sub + 0x410);
            dest[4] = src2[0];
            dest[5] = src2[1];
            dest[6] = src2[2];
            dest[7] = src2[3];
            dest += 8;
            sub += 0x20;
        }
    }

    if ((flags & 0x80000000ULL * 0 + 0x8000000ULL) != 0) { /* 0x8000000 (0x800 << 16) */
        VIF_FLUSHA_ONCE();
        EMIT_HEADER(0x6c01007a);

        COPY_VEC(4, 0x4d0);
        dest += 8;
    }

    if ((flags & 0xffffffffffdfffffULL) != 0 || *(u64 *)(ctx + 0x330) != 0 || *(u64 *)(ctx + 0x3f0) != 0) {
        u32 *dma_tag;
        u32 *extra_hdr;
        s32 count = 0;

        if (!had_init) {
            EMIT_HEADER(0x13000000);
            dest += 4;
        }

        dma_tag = dest;
        dest += 4;
        extra_hdr = dest;
        dest += 4;

        if ((flags & RS_DIRTY_PRMODE) != 0) {
            COPY_VEC(0, RS_MISC_REG(1));   /* PRMODECONT */

            COPY_VEC(4, RS_MISC_REG(0));   /* PRMODE */
            dest += 8;
            count += 2;
        }

        if ((flags & RS_DIRTY_PRMODECONT) != 0) {
            COPY_VEC(0, RS_MISC_REG(1));   /* PRMODECONT */
            dest += 4;
            count += 1;
        }

        if ((flags & RS_DIRTY_TEXA) != 0) {
            COPY_VEC(0, RS_MISC_REG(2));   /* TEXA */
            dest += 4;
            count += 1;
        }

        if ((flags & RS_DIRTY_IMAGE_TRANSFER) != 0) {
            COPY_VEC(0, RS_MISC_REG(3));   /* BITBLTBUF */

            COPY_VEC(4, RS_MISC_REG(5));   /* TRXPOS */

            COPY_VEC(8, RS_MISC_REG(6));   /* TRXREG */

            COPY_VEC(12, RS_MISC_REG(4));  /* TRXDIR */
            dest += 16;
            count += 4;
        }

        u8 *sub = ctx;
        for (i = 0; i < 2; i++) {
            u64 sub_flag = *(u64 *)(sub + 0x330);
            if (sub_flag != 0) {
                u8 *base = sub + 0x280;

                if ((sub_flag & GS_DIRTY_ALPHA) != 0) {
                    PUSH_REG(GS_CTX_FIELD(alpha));
                }

                u64 sub_b0 = *(u64 *)(base + 0xb0);

                if ((sub_b0 & GS_DIRTY_SCISSOR) != 0) {
                    PUSH_REG(GS_CTX_FIELD(scissor));
                }

                if ((sub_b0 & GS_DIRTY_ZBUF) != 0) {
                    PUSH_REG(GS_CTX_FIELD(zbuf));
                }

                if ((sub_b0 & GS_DIRTY_FBA) != 0) {
                    PUSH_REG(GS_CTX_FIELD(fba));
                }

                if ((sub_b0 & GS_DIRTY_TEST) != 0) {
                    PUSH_REG(GS_CTX_FIELD(test));
                }

                if ((sub_b0 & GS_DIRTY_FRAME) != 0) {
                    PUSH_REG(GS_CTX_FIELD(frame));
                }

                if ((sub_b0 & GS_DIRTY_XYOFFSET) != 0) {
                    PUSH_REG(GS_CTX_FIELD(xyoffset));
                }

                if ((sub_b0 & GS_DIRTY_CLAMP) != 0) {
                    PUSH_REG(GS_CTX_FIELD(clamp));
                }

                if ((sub_b0 & GS_DIRTY_TEX1) != 0) {
                    PUSH_REG(GS_CTX_FIELD(tex1));
                }

                if ((sub_b0 & GS_DIRTY_TEX0) != 0) {   /* tex0, plus clamp / miptbp1 chosen by tex_mode (base + 0xb8) */
                    s32 mode = *(s32 *)(base + 0xb8);
                    if (mode == 1) {
                        dest[0] = *(u32 *)(base + 0x90);
                        dest[1] = *(u32 *)(base + 0x94);
                        dest[2] = *(u32 *)(base + 0x98);
                        dest[3] = *(u32 *)(base + 0x9c);

                        dest[4] = *(u32 *)(base + 0x70);
                        dest[5] = *(u32 *)(base + 0x74);
                        dest[6] = *(u32 *)(base + 0x78);
                        dest[7] = *(u32 *)(base + 0x7c);

                        dest[8] = *(u32 *)(base + 0x80);
                        dest[9] = *(u32 *)(base + 0x84);
                        dest[10] = *(u32 *)(base + 0x88);
                        dest[11] = *(u32 *)(base + 0x8c);
                        dest += 12;
                        count += 3;
                    } else if (mode == 3 || mode == 2) {
                        dest[0] = *(u32 *)(base + 0x90);
                        dest[1] = *(u32 *)(base + 0x94);
                        dest[2] = *(u32 *)(base + 0x98);
                        dest[3] = *(u32 *)(base + 0x9c);

                        dest[4] = *(u32 *)(base + 0x70);
                        dest[5] = *(u32 *)(base + 0x74);
                        dest[6] = *(u32 *)(base + 0x78);
                        dest[7] = *(u32 *)(base + 0x7c);
                        dest += 8;
                        count += 2;
                    } else if (mode == 4) {
                        dest[0] = *(u32 *)(base + 0x90);
                        dest[1] = *(u32 *)(base + 0x94);
                        dest[2] = *(u32 *)(base + 0x98);
                        dest[3] = *(u32 *)(base + 0x9c);
                        dest += 4;
                        count += 1;
                    }
                }
                *(u64 *)(base + 0xb0) = 0;
            }
            sub += 0xc0;
        }

        hdr_src[3] = (count + 1) | 0x50000000;
        dma_tag[0] = hdr_src[0];
        dma_tag[1] = hdr_src[1];
        dma_tag[2] = hdr_src[2];
        dma_tag[3] = hdr_src[3];

        *(u64 *)&extra_hdr[0] = ((u64)(s64)count) | 0x1000000000008000ULL;
        *(u64 *)&extra_hdr[2] = 0xe;
    }

    *(u32 *)(ctx + 0x608) = (u32)((u8 *)dest - *(u8 **)(ctx + 0x574)) >> 4;
    *(u64 *)(ctx + 0x600) = 0;
}
