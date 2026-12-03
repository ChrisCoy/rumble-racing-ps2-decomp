/* @orig func_001096C0 0x001096C0 */
#include "ps2types.h"

/*
 * GsGetIMR - PS2 EE syscall 0x70 (gets the GS interrupt mask register).
 * EE kernel syscall 112 ($v1 = 112). The arguments reach the kernel in $a0..$t3 exactly as the caller
 * left them (all eight are taken as they are on entry, nothing runs before the syscall) and the kernel's $v0
 * is returned untouched; only the `syscall` instruction itself is inline asm.
 */
u32 GsGetIMR(void)
{
    register u32 v0 __asm__("$2");
    register s64 v1 __asm__("$3") = 112;
    register u64 a0 __asm__("$4");
    register u64 a1 __asm__("$5");
    register u64 a2 __asm__("$6");
    register u64 a3 __asm__("$7");
    register u64 t0 __asm__("$8");
    register u64 t1 __asm__("$9");
    register u64 t2 __asm__("$10");
    register u64 t3 __asm__("$11");
    __asm__ volatile("" : "=r"(a0), "=r"(a1), "=r"(a2), "=r"(a3), "=r"(t0), "=r"(t1), "=r"(t2), "=r"(t3));
    __asm__ volatile("syscall" : "=r"(v0), "+r"(v1) : "r"(a0), "r"(a1), "r"(a2), "r"(a3), "r"(t0), "r"(t1), "r"(t2), "r"(t3) : "memory");
    return v0;
}
