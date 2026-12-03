/* @orig func_00101B68 0x00101B68 */
#include "ps2types.h"

/*
 * func_00101B68:
 * Computes packed 32-bit (x, y) coordinates based on a 64-bit value at offset 0x30
 * and inputs (a1 = x, a2 = y, a3 = flag), then stores the packed 64-bit doubleword to offset 0x20.
 *
 * Notice the original function extracts fields from 64-bit register data using 64-bit
 * shift/mask operations (ld, dsrl, dsrl32, dsll, dsll32, dsra32, dsubu, daddiu, sd).
 * In MIPS R5900, arguments a1, a2 are sign-extended from 16-bit parameters via sll/sra.
 * The high 32 bits of the stored 64-bit word contain ((y - ((data >> 48 & 0x7ff) + 1)/2) * 16 + (flag ? 8 : 0)),
 * and the low 32 bits contain ((x - ((data >> 16 & 0x7ff) + 1)/2) * 16).
 */
void sceGsSetHalfOffset2(u8 *obj, s32 a1, s32 a2, s32 a3)
{
    u64 data = *(u64 *)(obj + 0x30);
    s64 x = (s16)a1;
    s64 y = (s16)a2;

    s64 v1 = (s64)(s32)((u32)(data >> 16) & 0x7FF);
    s64 v0 = (s64)(s32)((u32)(data >> 48) & 0x7FF);

    v0 = (u64)(v0 + 1) >> 1;
    v1 = (u64)(v1 + 1) >> 1;

    y = y - v0;
    x = x - v1;

    u64 hi;
    if ((s16)a3 != 0) {
        hi = (u64)(s32)((y << 4) + 8) << 32;
    } else {
        hi = (u64)y << 36;
    }

    u64 lo = (u64)(x << 4);

    *(u64 *)(obj + 0x20) = lo | hi;
}
