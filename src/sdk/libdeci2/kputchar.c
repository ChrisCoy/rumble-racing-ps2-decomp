/* @orig func_0010ABC0 0x0010ABC0 */
#include "ps2types.h"

/* Waits for the SIO TX FIFO to have space, writes a character, and returns it. */
s32 kputchar(s32 ch) {
    volatile u32 *sio_isr = (volatile u32 *)0x1000F130;
    volatile u8 *sio_txfifo = (volatile u8 *)0x1000F180;

    while ((*sio_isr & 0x8000) != 0) {
    }

    *sio_txfifo = (u8)ch;
    return ch;
}
