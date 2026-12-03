/* @orig func_001209B0 0x001209B0 */
#include "ps2types.h"

/*
 * util_mem_set - Optimized memset implementation using 128-bit quadword stores (sq / MMI instructions)
 *
 * Parameters:
 *   dest  ($a0 / $a1 in caller/callee context): destination memory pointer
 *   val   ($a1): byte value to fill
 *   count ($a2): number of bytes to fill
 *
 * For small buffers (< 32 bytes), fills byte-by-byte.
 * For larger buffers, aligns destination to 16 bytes, broadcasts the fill byte across a 128-bit
 * vector using pcpyh/pcpyld, unrolls 64-byte chunks with 4 quadword stores (sq), then 16-byte
 * chunks with 1 quadword store (sq), and finally finishes any remaining bytes individually.
 *
 * Note on disassembly: The standard MIPS disassembler decodes R5900 quadword stores (sq) and
 * MMI vector instructions (pcpyh, pcpyld, mfsa/mtsa, etc.) as unknown bytes or misdecoded instructions
 * (e.g., ext/addu.qb for sq $v0, 0($a1)).
 */
void util_mem_set(u8 *dest, u32 val, u32 count) {
    u8 byte_val = (u8)val;

    if (count < 0x20) {
        while (count != 0) {
            *dest++ = byte_val;
            count--;
        }
    } else {
        u32 align_bytes = (0x10 - (u32)dest) & 0xF;
        while (align_bytes > 0) {
            *dest++ = byte_val;
            count--;
            align_bytes--;
        }

        /* 128-bit pattern generation: replicate byte across all 16 bytes */
        u128 pattern;
        u64 half_pat;
        u32 word_pat = (u32)byte_val | ((u32)byte_val << 8);
        word_pat = word_pat | (word_pat << 16);
        half_pat = ((u64)word_pat << 32) | word_pat;
        pattern = (u128){half_pat, half_pat};

        while (count >= 0x40) {
            *(u128 *)(dest + 0x00) = pattern;
            *(u128 *)(dest + 0x10) = pattern;
            *(u128 *)(dest + 0x20) = pattern;
            *(u128 *)(dest + 0x30) = pattern;
            dest += 0x40;
            count -= 0x40;
        }

        while (count >= 0x10) {
            *(u128 *)dest = pattern;
            dest += 0x10;
            count -= 0x10;
        }

        while (count != 0) {
            *dest++ = byte_val;
            count--;
        }
    }
}
