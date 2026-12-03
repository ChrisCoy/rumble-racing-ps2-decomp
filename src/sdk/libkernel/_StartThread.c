/* @orig func_001091C0 0x001091C0 */
#include "ps2types.h"

/*
 * PS2 EE kernel syscall stub for _StartThread (syscall 0x22); C cannot express setting $v1 and invoking syscall directly.
 * EE kernel syscall 34 ($v1 = 34). The arguments reach the kernel in $a0..$t3 exactly as the caller
 * left them (all eight are taken as they are on entry, nothing runs before the syscall) and the kernel's $v0
 * is returned untouched; only the `syscall` instruction itself is inline asm.
 */
s32 _StartThread(u64 a0_in, u64 a1_in)
{
    register s32 v0 __asm__("$2");
    register s64 v1 __asm__("$3") = 34;
    register u64 a0 __asm__("$4");
    register u64 a1 __asm__("$5");
    register u64 a2 __asm__("$6");
    register u64 a3 __asm__("$7");
    register u64 t0 __asm__("$8");
    register u64 t1 __asm__("$9");
    register u64 t2 __asm__("$10");
    register u64 t3 __asm__("$11");
    (void)a0_in;
    (void)a1_in;
    __asm__ volatile("" : "=r"(a0), "=r"(a1), "=r"(a2), "=r"(a3), "=r"(t0), "=r"(t1), "=r"(t2), "=r"(t3));
    __asm__ volatile("syscall" : "=r"(v0), "+r"(v1) : "r"(a0), "r"(a1), "r"(a2), "r"(a3), "r"(t0), "r"(t1), "r"(t2), "r"(t3) : "memory");
    return v0;
}
