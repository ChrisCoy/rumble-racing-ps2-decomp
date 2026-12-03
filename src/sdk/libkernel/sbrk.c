/* @orig func_001099F8 0x001099F8 */
#include "ps2types.h"

/*
 * func_001099F8 (sbrk)
 *
 * Allocates heap space by advancing the heap pointer (D_001DBF64).
 * Disables interrupts (DI) during allocation if they were enabled (CP0 Status EDI/EIE bit 0x10000),
 * calls func_00109380 (EndOfHeap) to check limits, and sets errno (*func_00117AB8() = 12 / ENOMEM)
 * on overflow before restoring interrupts (EI).
 *
 * Note: R5900 COP0 instructions '.word 0x42000039' (0x42000039), '.word 0x42000038' (0x42000038), '.word 0x0000040f' (.word 0x0000040f),
 * and mfc0 Status ($12) cannot be fully expressed in standard C without inline asm.
 */

extern u32 EndOfHeap(void);
extern s32 *libc_get_reent(void);

extern u8 *D_001DBF64;

void *sbrk(s32 increment) {
    u32 status;
    u32 had_interrupts;
    u8 *old_brk;
    u8 *new_brk;
    u32 end_of_heap;

    __asm__ volatile("mfc0 %0, $12" : "=r"(status));
    had_interrupts = status & 0x10000;

    if (had_interrupts != 0) {
        do {
            __asm__ volatile(".word 0x42000039\n .word 0x0000040f" ::: "memory"); /* .word 0x42000039; .word 0x0000040f */
            __asm__ volatile("mfc0 %0, $12" : "=r"(status));
        } while ((status & 0x10000) != 0);
    }

    old_brk = D_001DBF64;
    end_of_heap = EndOfHeap();
    new_brk = old_brk + increment;

    if (end_of_heap < (u32)new_brk) {
        s32 *errno_ptr = libc_get_reent();
        *errno_ptr = 12; /* ENOMEM */

        if (had_interrupts != 0) {
            __asm__ volatile(".word 0x42000038" ::: "memory"); /* .word 0x42000038 */
        }
        return (void *)-1;
    }

    if (had_interrupts != 0) {
        D_001DBF64 = new_brk;
        __asm__ volatile(".word 0x42000038" ::: "memory"); /* .word 0x42000038 */
    } else {
        D_001DBF64 = new_brk;
    }

    return old_brk;
}
