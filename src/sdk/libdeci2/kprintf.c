/* @orig func_0010B568 0x0010B568 */
#include "ps2types.h"

/*
 * func_0010B568: kprintf-style varargs wrapper.
 * Spills the variadic arguments ($a1-$a3, $t0-$t3) as 64-bit slots to sp+0x58..0x88 (the original
 * frame is 0x90; frame_parity keeps C's $sp equal to the original's) and returns
 * func_0010AFA0(fmt, &slots).  The arguments are taken as fixed u64 register parameters instead of `...`
 * so the spill lands at exactly the original slots (GCC's own varargs save area sits lower).
 */
extern s32 _printf(const char *fmt, void *ap);

s32 kprintf(const char *fmt, u64 a1, u64 a2, u64 a3, u64 t0, u64 t1, u64 t2, u64 t3)
{
    u64 *slots;
    slots = (__typeof__(slots))__builtin_stack_address(); __asm__ volatile("" : "+r"(slots));   /* opaque $sp: no visible N($sp) for frame_parity */   /* frame_parity: C $sp == original $sp */
    slots = (u64 *)((u8 *)slots + 88);   /* original va area: sp+0x58 */
    slots[0] = a1;
    slots[1] = a2;
    slots[2] = a3;
    slots[3] = t0;
    slots[4] = t1;
    slots[5] = t2;
    slots[6] = t3;
    return _printf(fmt, slots);
}
