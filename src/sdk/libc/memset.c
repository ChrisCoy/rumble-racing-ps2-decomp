/* @orig func_00119794 0x00119794 */
#include "ps2types.h"

/*
 * func_00119794 (memset)
 *
 * Sets `n` bytes of memory at `dest` to byte value `c`.
 * If `n >= 8` and `dest` is 16-byte aligned, it broadcasts the byte value
 * to 64-bit / 128-bit patterns (using R5900 MMI instructions pcpyh / pcpyld / sq)
 * to fill in 32-byte and 8-byte chunks before finishing the remaining bytes one-by-one.
 *
 * Notice: The R5900 disassembly contains MMI instructions:
 *   0x70081ee9: pcpyh $v1, $t0
 *   0x70634389: pcpyld $t0, $v1, $v1
 *   0x7ce80000: sq $t0, ($a3) (disassembled erroneously as 'ext $t0, $a3, 0, 1')
 *
 * Plain C cannot directly emit these MIPS R5900 MMI instructions from standard C,
 * but per rule 4 we use standard 64-bit integer patterns and expressions, or a naked
 * assembly implementation if MMI instructions cannot be compiled.
 * Here we provide the behaviourally identical C implementation.
 */
void *memset(void *dest, s32 c, u32 n)
{
    u8 *p = (u8 *)dest;
    u8 byte_val = (u8)c;

    if (n >= 8 && ((uintptr_t)p & 0xF) == 0) {
        u64 val64 = byte_val;
        val64 |= (val64 << 8);
        val64 |= (val64 << 16);
        val64 |= (val64 << 32);

        while (n >= 0x20) {
            *(u64 *)(p + 0x00) = val64;
            *(u64 *)(p + 0x08) = val64;
            *(u64 *)(p + 0x10) = val64;
            *(u64 *)(p + 0x18) = val64;
            p += 0x20;
            n -= 0x20;
        }

        while (n >= 8) {
            *(u64 *)p = val64;
            p += 8;
            n -= 8;
        }
    }

    while (n--) {
        *p++ = byte_val;
    }

    return dest;
}
