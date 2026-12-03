#include "ps2types.h"

extern void sceSifAddCmdHandler(s32 cid, void *handler, void *data);

/* Registers a SIF command handler with EE interrupts disabled. */
void iop_sif_add_cmd_handler(s32 cid, void *handler, void *data)
{
    u32 status;
    do {
        __asm__ volatile(
            ".word 0x42000039\n\t"
            ".word 0x0000040f\n\t"
            "mfc0 %0, $12"
            : "=r"(status));
    } while (status & 0x10000);
    sceSifAddCmdHandler(cid, handler, data);
    __asm__ volatile(".word 0x42000038");
}
