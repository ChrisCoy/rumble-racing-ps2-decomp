/* @orig func_00120650 0x00120650 */
#include "ps2types.h"

extern u32 util_mem_copy(u32 dst, u32 src, u32 n);

/*
 * Backward memory copy (memmove reverse / overlapping copy).
 * If destination > source and regions overlap (src < dst < src + n), copies
 * backwards to safely avoid clobbering, choosing 16-byte (MMI/quadword),
 * 8-byte (doubleword), 4-byte (word), 2-byte (halfword), or byte alignment.
 * Otherwise falls back to util_mem_copy (forward copy / memcpy).
 */
u32 util_mem_move(u32 dst, u32 src, u32 n)
{
    if ((s32)src < (s32)dst) {
        u32 dst_end = dst + n;
        u32 src_end = src + n;

        if (dst < src_end) {
            u32 align_check = dst_end | src_end | n;

            if ((align_check & 0xF) == 0) {
                u32 count = n >> 4;
                while (count >= 8) {
                    u128 q0 = ((u128 *)(src_end - 0x80))[0];
                    u128 q1 = ((u128 *)(src_end - 0x80))[1];
                    u128 q2 = ((u128 *)(src_end - 0x80))[2];
                    u128 q3 = ((u128 *)(src_end - 0x80))[3];
                    u128 q4 = ((u128 *)(src_end - 0x80))[4];
                    u128 q5 = ((u128 *)(src_end - 0x80))[5];
                    u128 q6 = ((u128 *)(src_end - 0x80))[6];
                    u128 q7 = ((u128 *)(src_end - 0x80))[7];

                    ((u128 *)(dst_end - 0x80))[0] = q0;
                    ((u128 *)(dst_end - 0x80))[1] = q1;
                    ((u128 *)(dst_end - 0x80))[2] = q2;
                    ((u128 *)(dst_end - 0x80))[3] = q3;
                    ((u128 *)(dst_end - 0x80))[4] = q4;
                    ((u128 *)(dst_end - 0x80))[5] = q5;
                    ((u128 *)(dst_end - 0x80))[6] = q6;
                    ((u128 *)(dst_end - 0x80))[7] = q7;

                    dst_end -= 0x80;
                    src_end -= 0x80;
                    count -= 8;
                }
                while (count != 0) {
                    *(u128 *)(dst_end - 0x10) = *(u128 *)(src_end - 0x10);
                    dst_end -= 0x10;
                    src_end -= 0x10;
                    count--;
                }
            } else if ((align_check & 7) == 0) {
                u32 count = n >> 3;
                while (count >= 8) {
                    u64 d0 = *(u64 *)(src_end - 0x40);
                    u64 d1 = *(u64 *)(src_end - 0x38);
                    u64 d2 = *(u64 *)(src_end - 0x30);
                    u64 d3 = *(u64 *)(src_end - 0x28);
                    u64 d4 = *(u64 *)(src_end - 0x20);
                    u64 d5 = *(u64 *)(src_end - 0x18);
                    u64 d6 = *(u64 *)(src_end - 0x10);
                    u64 d7 = *(u64 *)(src_end - 0x8);

                    count -= 8;

                    *(u64 *)(dst_end - 0x40) = d0;
                    *(u64 *)(dst_end - 0x38) = d1;
                    *(u64 *)(dst_end - 0x30) = d2;
                    *(u64 *)(dst_end - 0x28) = d3;
                    *(u64 *)(dst_end - 0x20) = d4;
                    *(u64 *)(dst_end - 0x18) = d5;
                    *(u64 *)(dst_end - 0x10) = d6;
                    *(u64 *)(dst_end - 0x8) = d7;

                    dst_end -= 0x40;
                    src_end -= 0x40;
                }
                while (count != 0) {
                    *(u64 *)(dst_end - 8) = *(u64 *)(src_end - 8);
                    dst_end -= 8;
                    src_end -= 8;
                    count--;
                }
            } else if ((align_check & 3) == 0) {
                u32 count = n >> 2;
                while (count >= 8) {
                    u32 w0 = *(u32 *)(src_end - 0x20);
                    u32 w1 = *(u32 *)(src_end - 0x1C);
                    u32 w2 = *(u32 *)(src_end - 0x18);
                    u32 w3 = *(u32 *)(src_end - 0x14);
                    u32 w4 = *(u32 *)(src_end - 0x10);
                    u32 w5 = *(u32 *)(src_end - 0xC);
                    u32 w6 = *(u32 *)(src_end - 0x8);
                    u32 w7 = *(u32 *)(src_end - 0x4);

                    count -= 8;

                    *(u32 *)(dst_end - 0x20) = w0;
                    *(u32 *)(dst_end - 0x1C) = w1;
                    *(u32 *)(dst_end - 0x18) = w2;
                    *(u32 *)(dst_end - 0x14) = w3;
                    *(u32 *)(dst_end - 0x10) = w4;
                    *(u32 *)(dst_end - 0xC) = w5;
                    *(u32 *)(dst_end - 0x8) = w6;
                    *(u32 *)(dst_end - 0x4) = w7;

                    dst_end -= 0x20;
                    src_end -= 0x20;
                }
                while (count != 0) {
                    *(u32 *)(dst_end - 4) = *(u32 *)(src_end - 4);
                    dst_end -= 4;
                    src_end -= 4;
                    count--;
                }
            } else if ((align_check & 1) == 0) {
                u32 count = n >> 1;
                while (count >= 8) {
                    u16 h0 = *(u16 *)(src_end - 0x10);
                    u16 h1 = *(u16 *)(src_end - 0xE);
                    u16 h2 = *(u16 *)(src_end - 0xC);
                    u16 h3 = *(u16 *)(src_end - 0xA);
                    u16 h4 = *(u16 *)(src_end - 0x8);
                    u16 h5 = *(u16 *)(src_end - 0x6);
                    u16 h6 = *(u16 *)(src_end - 0x4);
                    u16 h7 = *(u16 *)(src_end - 0x2);

                    count -= 8;

                    *(u16 *)(dst_end - 0x10) = h0;
                    *(u16 *)(dst_end - 0xE) = h1;
                    *(u16 *)(dst_end - 0xC) = h2;
                    *(u16 *)(dst_end - 0xA) = h3;
                    *(u16 *)(dst_end - 0x8) = h4;
                    *(u16 *)(dst_end - 0x6) = h5;
                    *(u16 *)(dst_end - 0x4) = h6;
                    *(u16 *)(dst_end - 0x2) = h7;

                    dst_end -= 0x10;
                    src_end -= 0x10;
                }
                while (count != 0) {
                    *(u16 *)(dst_end - 2) = *(u16 *)(src_end - 2);
                    dst_end -= 2;
                    src_end -= 2;
                    count--;
                }
            } else {
                u32 count = n;
                while (count >= 8) {
                    u8 b0 = *(u8 *)(src_end - 8);
                    u8 b1 = *(u8 *)(src_end - 7);
                    u8 b2 = *(u8 *)(src_end - 6);
                    u8 b3 = *(u8 *)(src_end - 5);
                    u8 b4 = *(u8 *)(src_end - 4);
                    u8 b5 = *(u8 *)(src_end - 3);
                    u8 b6 = *(u8 *)(src_end - 2);
                    u8 b7 = *(u8 *)(src_end - 1);

                    count -= 8;

                    *(u8 *)(dst_end - 8) = b0;
                    *(u8 *)(dst_end - 7) = b1;
                    *(u8 *)(dst_end - 6) = b2;
                    *(u8 *)(dst_end - 5) = b3;
                    *(u8 *)(dst_end - 4) = b4;
                    *(u8 *)(dst_end - 3) = b5;
                    *(u8 *)(dst_end - 2) = b6;
                    *(u8 *)(dst_end - 1) = b7;

                    dst_end -= 8;
                    src_end -= 8;
                }
                while (count != 0) {
                    *(u8 *)(dst_end - 1) = *(u8 *)(src_end - 1);
                    dst_end -= 1;
                    src_end -= 1;
                    count--;
                }
            }

            return dst;
        }
    }

    return util_mem_copy(dst, src, n);
}
