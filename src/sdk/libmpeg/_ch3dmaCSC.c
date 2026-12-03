/* @orig func_00106DA8 0x00106DA8 */
#include "ps2types.h"

/*
 * PS2 Hardware registers / globals:
 * 0x1000e010: D_STAT (DMA status/interrupt acknowledge)
 * 0x1000b020: D_PCR (DMA priority control / stall) or channel 3 DMA status
 * 0x1000b000: D3_CHCR (DMA Channel 3 Control Register)
 * 0x1000b010: D3_MADR (DMA Channel 3 Memory Address Register)
 * 0x10002000: IPU DMA / register
 * 0x1000b020: D3_QWC
 *
 * Globals:
 * 0x001e0000 - 0x4a40 = 0x001db5c0: D_001DB5C0
 * 0x001e0000 - 0x4a38 = 0x001db5c8: D_001DB5C8 (structure or array)
 *
 * Instruction 0x42000038 is R5900 'ei' (enable interrupts) or 'eret'.
 * Note: opcode 010000 (COP0), rs=10000 (0x10), 0x38 = 0b111000 -> ERET in MIPS COP0.
 */

struct DmaQueueEntry {
    s32 state;
    u32 madr;
    u32 qwc;
    u32 chcr;
};

extern s32 D_001DB5C0;
extern struct DmaQueueEntry D_001DB5C8;

/*
 * func_00106DA8 (_ch3dmaCSC)
 *
 * DMA Channel 3 (IPU to memory / CSC) interrupt handler / completion routine.
 * Clears DMA interrupt bit for channel 3 (bit 3 -> value 8).
 * Checks status; if busy or error, sets D_001DB5C0 to 1 and returns 0.
 * Otherwise, advances the transfer queue, kicks off next DMA if pending,
 * increments counter, executes sync/eret, and returns 0.
 */
s32 _ch3dmaCSC(void) {
    *(volatile u32 *)0x1000E010 = 8;

    if (*(volatile u32 *)0x1000B020 != 0 || (*(volatile u32 *)0x1000B000 & 0x100) != 0) {
        D_001DB5C0 = 1;
        return 0;
    }

    if (D_001DB5C8.state == 0) {
        *(volatile u32 *)0x1000B010 = D_001DB5C8.madr;
        *(volatile u32 *)0x1000B020 = D_001DB5C8.qwc;
        *(volatile u32 *)0x1000B000 = 0x100;
        *(volatile u32 *)0x10002000 = D_001DB5C8.chcr | 0x70000000;
    }

    D_001DB5C8.state++;

    __asm__ volatile("sync\n\t"
                     ".word 0x42000038\n\t");

    return 0;
}
