/* @orig func_00109D98 0x00109D98 */
#include "ps2types.h"

extern void _sceIDC(u32 start, u32 size);

/*
 * Disable interrupts (if enabled), align addresses to 64-byte cache line boundaries,
 * call _sceIDC (cache flush/invalidate routine), and restore interrupts.
 *
 * Uses inline assembly for CP0 Status manipulation, DI (0x42000039), SYNC.P (0x0000040f),
 * and EI (0x42000038) instructions which cannot be expressed in standard C.
 */
void InvalidDCache(u32 addr, u32 size)
{
    u32 status;
    u32 was_ie;

    __asm__ volatile("mfc0 %0, $12" : "=r"(status));
    was_ie = status & 0x10000;

    if (was_ie) {
        do {
            __asm__ volatile(".word 0x42000039\n"  /* .word 0x42000039 */
                             ".word 0x0000040f\n"
                             "mfc0 %0, $12" : "=r"(status));
        } while (status & 0x10000);
    }

    _sceIDC(addr & ~0x3FU, size & ~0x3FU);

    if (was_ie) {
        __asm__ volatile(".word 0x42000038");     /* .word 0x42000038 */
    }
}
