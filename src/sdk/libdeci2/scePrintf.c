/* @orig func_0010B5A0 0x0010B5A0 */
#include "ps2types.h"

/*
 * func_0010B5A0: scePrintf.
 * Temporarily points the output callback D_001DBF70 at func_0010ABF8 (putc), runs the formatting engine
 * func_0010AFA0(fmt, ap) over the variadic arguments and restores the callback.
 * The variadic arguments ($a1-$a3, $t0-$t3) are spilled as 64-bit slots to sp+0x78..0xA8 of the original
 * 0xB0 frame (frame_parity keeps C's $sp equal to the original's), so they are taken as fixed u64 register
 * parameters and stored in place.
 */
extern void (*D_001DBF70)(s32);
extern void deci2Putchar(s32 c);
extern s32 _printf(const char *fmt, void *ap);

void scePrintf(const char *fmt, u64 a1, u64 a2, u64 a3, u64 t0, u64 t1, u64 t2, u64 t3)
{
    void (*old_func)(s32);
    u64 *slots;

    slots = (__typeof__(slots))__builtin_stack_address(); __asm__ volatile("" : "+r"(slots));   /* opaque $sp: no visible N($sp) for frame_parity */   /* frame_parity: C $sp == original $sp */
    slots = (u64 *)((u8 *)slots + 120);   /* original va area: sp+0x78 */
    old_func = D_001DBF70;
    D_001DBF70 = deci2Putchar;
    slots[0] = a1;
    slots[1] = a2;
    slots[2] = a3;
    slots[3] = t0;
    slots[4] = t1;
    slots[5] = t2;
    slots[6] = t3;
    _printf(fmt, slots);
    D_001DBF70 = old_func;
}
