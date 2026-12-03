/* @orig func_00109860 0x00109860 */
#include "ps2types.h"

extern void SetVSyncFlag(void *arg0, void *arg1);

/*
 * func_00109860: VSync2
 * Registers stack buffers with func_00109710, clears INTC_STAT bit 2,
 * waits until INTC_STAT bit 2 is set or the stack flag is updated,
 * acknowledges INTC_STAT, and returns the 64-bit value at sp+8.
 */
u64 VSync2(void) {
    u64 stack[3];
    volatile u32 * const intc_stat = (volatile u32 *)0x1000f000;

    SetVSyncFlag(&stack[0], (u8 *)&stack[0] + 8);

    *(volatile u32 *)&stack[0] = 0;
    *intc_stat = 4;

    while ((*intc_stat & 4) == 0) {
        if (*(volatile u32 *)&stack[0] != 0) {
            break;
        }
    }

    *intc_stat = 4;
    return stack[1];
}
