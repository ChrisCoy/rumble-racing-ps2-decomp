/* @orig func_00119690 0x00119690 */
#include "ps2types.h"

/*
 * func_00119690 (memmove)
 *
 * Copies 'n' bytes from 'src' to 'dest'. Handles overlapping memory regions
 * by copying backwards when src < dest < src + n.
 * When copying forwards:
 * - If both pointers are 16-byte aligned and size >= 32, copies 32 bytes per iteration
 *   using 128-bit MMI instructions (lq/sq). Note that standard disassemblers misidentify
 *   R5900 lq/sq (opcodes 0x78.. / 0x7c..) as MIPS ASEs (e.g. andi.b / ext).
 * - Then copies remaining 8-byte chunks using ld/sd (64-bit).
 * - Finally copies any remaining bytes one by one.
 */


void *memmove(void *dest, const void *src, u32 n) {
    u8 *d = (u8 *)dest;
    const u8 *s = (const u8 *)src;

    if (s < d && d < s + n) {
        // Overlapping: copy backwards
        const u8 *src_end = s + n;
        u8 *dest_end = d + n;
        s32 count = (s32)n - 1;

        if (count != -1) {
            do {
                src_end--;
                dest_end--;
                count--;
                *dest_end = *src_end;
            } while (count != -1);
        }
    } else {
        // Copy forwards
        if (n >= 32 && (((u32)s | (u32)d) & 0xF) == 0) {
            const u128 *src_qword = (const u128 *)s;
            u128 *dest_qword = (u128 *)d;

            // Copy 32 bytes (2x 128-bit quadwords) per loop
            do {
                dest_qword[0] = src_qword[0];
                dest_qword[1] = src_qword[1];
                src_qword += 2;
                dest_qword += 2;
                n -= 32;
            } while (n >= 32);

            s = (const u8 *)src_qword;
            d = (u8 *)dest_qword;

            // Copy 8-byte chunks (64-bit)
            while (n >= 8) {
                *(u64 *)d = *(const u64 *)s;
                s += 8;
                d += 8;
                n -= 8;
            }
        }

        // Copy remaining bytes
        s32 count = (s32)n - 1;
        while (count != -1) {
            *d++ = *s++;
            count--;
        }
    }

    return dest;
}
