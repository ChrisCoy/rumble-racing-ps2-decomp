/* @orig func_00100008 0x00100008 */
#include "ps2types.h"

/*
 * func_00100008: _start, the ELF entry point.
 *   1. clear BSS 0x001EEF80..0x0024B010 with 128-bit stores (do-while: the store at the end address included)
 *   2. SetupThread (syscall 60): gp 0x001F16F0, stack -1 (kernel default), size 0x10000, args 0x001F5C00,
 *      root 0x001000B8; $gp is set from $a0 before the syscall and $sp from its result
 *   3. SetupHeap (syscall 61): heap start 0x0024B010 (patched by build_full_elf.py, which looks for exactly
 *      `lui $a0,0x25` + `addiu $a0,$a0,-0x4ff0`), size -1
 *   4. FlushCache(0), `ei`, main(argc = *(0x001F5C00), argv = 0x001F5C04), Exit(main's result)
 * The control flow and calls are C; only what C cannot express is inline asm: the quadword store, loading $gp /
 * $sp around SetupThread (before any stack exists), the syscalls, `ei`, and SetupHeap's arguments in the encoding
 * the build and the sandbox mod injector patch.
 */
extern s32 FlushCache(u64 mode);                       /* FlushCache */
extern s32 game_main(u32 argc, u32 argv);             /* main */
extern void _Exit(u64 status) __attribute__((noreturn)); /* Exit */

/* the original uses no callee-saved register: keep GCC off them */
register u32 rsv_s0 __asm__("$16");
register u32 rsv_s1 __asm__("$17");
register u32 rsv_s2 __asm__("$18");
register u32 rsv_s3 __asm__("$19");
register u32 rsv_s4 __asm__("$20");
register u32 rsv_s5 __asm__("$21");
register u32 rsv_s6 __asm__("$22");
register u32 rsv_s7 __asm__("$23");
register u32 rsv_fp __asm__("$30");

__attribute__((noreturn)) void _start(void)
{
    u32 p = 0x001EEF80U;
    u32 more;

    do {
        __asm__ volatile("sq $0,0(%0)" :: "r"(p) : "memory");
        more = p < 0x0024B010U;
        p += 16;
    } while (more);

    {
        register u32 a0 __asm__("$4") = 0x001F16F0U;
        register u32 a1 __asm__("$5") = 0xFFFFFFFFU;
        register u32 a2 __asm__("$6") = 0x00010000U;
        register u32 a3 __asm__("$7") = 0x001F5C00U;
        register u32 t0 __asm__("$8") = 0x001000B8U;
        register u32 v1 __asm__("$3") = 60;
        __asm__ volatile("move $gp,%0\n\tsyscall\n\tmove $sp,$2"
                         : "+r"(a0), "+r"(v1) : "r"(a1), "r"(a2), "r"(a3), "r"(t0) : "$2", "memory");
    }
    /* SetupHeap(0x0024B010, -1) in the original's exact encoding: build_full_elf.py patches the heap start
       (`lui $a0,0x25` / `addiu $a0,$a0,-0x4ff0`) and the Debug Sandbox injector caps the size (`lui $a1,0` /
       `addiu $a1,$a1,-1` within 6 words before `li $v1,61` + `syscall`) */
    __asm__ volatile("lui $4,0x25\n\taddiu $4,$4,-0x4ff0\n\tlui $5,0\n\taddiu $5,$5,-1\n\tli $3,61\n\tsyscall"
                     ::: "$2", "$3", "$4", "$5", "memory");
    FlushCache(0);
    __asm__ volatile("ei" ::: "memory");
    _Exit((u64)(s64)game_main(*(u32 *)0x001F5C00U, 0x001F5C04U));
}
