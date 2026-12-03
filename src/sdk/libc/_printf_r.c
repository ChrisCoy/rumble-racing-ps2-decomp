/* @orig func_0011A888 0x0011A888 */
#include "ps2types.h"

/*
 * func_0011A888: _printf_r(reent, fmt, ...).
 * Spills the variadic arguments ($a2-$a3, $t0-$t3) as 64-bit slots to sp+0x50..0x78 of the original 0x80
 * frame (frame_parity keeps C's $sp equal to the original's) and returns
 * _vfprintf_r(reent, reent->_stdout (+0x8), fmt, (va_list)(sp+0x50)) (func_0011B4C8).
 * The variadic arguments are fixed u64 register parameters stored in place.
 */
extern s32 _vfprintf_r(void *reent, void *fp, const char *fmt, void *ap);

s32 _printf_r(void *reent, const char *fmt, u64 a2, u64 a3, u64 t0, u64 t1, u64 t2, u64 t3)
{
    u64 *slots;
    slots = (__typeof__(slots))__builtin_stack_address(); __asm__ volatile("" : "+r"(slots));   /* opaque $sp: no visible N($sp) for frame_parity */   /* frame_parity: C $sp == original $sp */
    slots = (u64 *)((u8 *)slots + 80);   /* original va area: sp+0x50 */
    slots[0] = a2;
    slots[1] = a3;
    slots[2] = t0;
    slots[3] = t1;
    slots[4] = t2;
    slots[5] = t3;
    return _vfprintf_r(reent, *(void **)((u8 *)reent + 8), fmt, slots);
}
