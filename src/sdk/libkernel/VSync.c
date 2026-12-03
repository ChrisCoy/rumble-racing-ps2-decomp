/* @orig func_00109820 0x00109820 */
#include "ps2types.h"

#define INTC_STAT (*(volatile u32 *)0x1000F000)

/*
 * VSync: Clears the VBlank interrupt status bit, waits until VBlank occurs,
 * and clears the status bit again.
 */
void VSync(void) {
    INTC_STAT = 4;
    while ((INTC_STAT & 4) == 0) {
    }
    INTC_STAT = 4;
}
