/* @orig func_00123ED0 0x00123ED0 */
#include "ps2types.h"

/**
 * res_lz_decompress - LZ77/RLE decompressor for compressed 'SHOC'/'Rdat' stream chunks.
 *
 * Decompresses `src` into `dst` until `dst_len` bytes are produced. Supports literal runs,
 * 128-bit/64-bit/16-bit unrolled RLE byte fills, and forward/reverse overlapping match copies.
 * Called by stream_process_chunks.
 * @orig func_00123ED0
 */
s32 res_lz_decompress(const u8 *src, u8 *dst, s32 dst_len) {
    u8 *dst_end = dst + dst_len;

    do {
        u32 tag = (u32)(*src++) << 8;
        tag |= *src++;

        if ((tag & 0x8800) == 0x8800) {
            u32 high = (tag >> 12) & 7;
            if (high == 0) {
                // Literal copy
                s32 count = tag & 0x7FF;
                while (count > 0) {
                    *dst++ = *src++;
                    count--;
                }
            } else {
                // Byte fill / RLE
                u32 offset = high | ((tag >> 5) & 0x38);
                u8 val = *(dst - offset);
                u32 len = (tag & 0xFF) + 3;

                if (len < 0x20) {
                    for (u32 i = len; i != 0; i--) {
                        *dst++ = val;
                    }
                } else {
                    u32 pre_align = (0x10 - (u32)(uintptr_t)dst) & 0xF;
                    u32 count = len;
                    for (s32 i = pre_align; i > 0; i--) {
                        *dst++ = val;
                        count--;
                    }

                    // 128-bit vector pattern broadcast
                    u16 v16 = ((u16)val << 8) | val;
                    u32 v32 = ((u32)v16 << 16) | v16;
                    u64 v64 = ((u64)v32 << 32) | v32;
                    u128 pattern;
                    ((u64 *)&pattern)[0] = v64;
                    ((u64 *)&pattern)[1] = v64;

                    while (count >= 0x40) {
                        ((u128 *)dst)[0] = pattern;
                        ((u128 *)dst)[1] = pattern;
                        ((u128 *)dst)[2] = pattern;
                        ((u128 *)dst)[3] = pattern;
                        dst += 0x40;
                        count -= 0x40;
                    }

                    while (count >= 0x10) {
                        *((u128 *)dst) = pattern;
                        dst += 0x10;
                        count -= 0x10;
                    }

                    while (count != 0) {
                        *dst++ = val;
                        count--;
                    }
                }
            }
        } else {
            // Match copy
            u32 len_tag = (tag >> 12) & 7;
            u32 offset = tag & 0xFFF;

            if (len_tag == 7) {
                len_tag += *src++;
            }

            u32 copy_len = len_tag + 3;
            u8 *match_src = dst - offset;

            if ((tag & 0x8000) == 0) {
                // Forward match copy
                u8 *cur_dst = dst;
                u32 rem_len = copy_len;

                // Handle single unaligned byte if both pointers are odd
                if (((uintptr_t)cur_dst & (uintptr_t)match_src & 1) != 0) {
                    *cur_dst++ = *match_src++;
                    rem_len--;
                }

                // If both pointers are 16-bit aligned
                if ((((uintptr_t)cur_dst | (uintptr_t)match_src) & 1) == 0) {
                    s32 unroll = rem_len >> 1;
                    u16 *d16 = (u16 *)cur_dst;
                    const u16 *s16 = (const u16 *)match_src;

                    while (unroll >= 8) {
                        /* the original loads all 8 elements BEFORE storing any: matters when the LZ match overlaps dst */
                        u16 h0 = s16[0], h1 = s16[1], h2 = s16[2], h3 = s16[3];
                        u16 h4 = s16[4], h5 = s16[5], h6 = s16[6], h7 = s16[7];
                        d16[0] = h0; d16[1] = h1; d16[2] = h2; d16[3] = h3;
                        d16[4] = h4; d16[5] = h5; d16[6] = h6; d16[7] = h7;
                        d16 += 8;
                        s16 += 8;
                        unroll -= 8;
                    }

                    while (unroll > 0) {
                        *d16++ = *s16++;
                        unroll--;
                    }

                    cur_dst = (u8 *)d16;
                    match_src = (u8 *)s16;

                    if ((rem_len & 1) != 0) {
                        *cur_dst = *match_src;
                    }
                } else {
                    // Byte-by-byte unrolled copy
                    while (rem_len >= 8) {
                        /* the original loads all 8 elements BEFORE storing any: matters when the LZ match overlaps dst */
                        u8 b0 = match_src[0], b1 = match_src[1], b2 = match_src[2], b3 = match_src[3];
                        u8 b4 = match_src[4], b5 = match_src[5], b6 = match_src[6], b7 = match_src[7];
                        cur_dst[0] = b0; cur_dst[1] = b1; cur_dst[2] = b2; cur_dst[3] = b3;
                        cur_dst[4] = b4; cur_dst[5] = b5; cur_dst[6] = b6; cur_dst[7] = b7;
                        cur_dst += 8;
                        match_src += 8;
                        rem_len -= 8;
                    }

                    while (rem_len != 0) {
                        *cur_dst++ = *match_src++;
                        rem_len--;
                    }
                }

                dst += copy_len;
            } else {
                // Reverse match copy
                match_src += 2;
                s32 blocks = (s32)copy_len >> 3;

                while (blocks > 0) {
                    /* the original loads all 8 elements BEFORE storing any: matters when the LZ match overlaps dst */
                    u8 r7 = match_src[-7], r6 = match_src[-6], r5 = match_src[-5], r4 = match_src[-4];
                    u8 r3 = match_src[-3], r2 = match_src[-2], r1 = match_src[-1], r0 = match_src[0];
                    dst[0] = r0; dst[1] = r1; dst[2] = r2; dst[3] = r3;
                    dst[4] = r4; dst[5] = r5; dst[6] = r6; dst[7] = r7;
                    dst += 8;
                    match_src -= 8;
                    blocks--;
                }

                for (s32 rem = copy_len & 7; rem > 0; rem--) {
                    *dst++ = *match_src--;
                }
            }
        }
    } while (dst < dst_end);
    return dst_len;
}
