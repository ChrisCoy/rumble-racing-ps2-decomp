/* @orig func_00106E60 0x00106E60 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern s32 AddDmacHandler(s32 channel, void *handler, s32 flag); /* AddDmacHandler */
extern void EnableDmac(s32 channel);
extern void _dispatchMpegCallback(u32 arg0, void *arg1);
extern void _Error(u32 arg0);
extern void DisableDmac(s32 channel);
extern void RemoveDmacHandler(s32 channel, s32 handler_id); /* RemoveDmacHandler */

/*
 * External globals
 */
extern volatile u32 D_001DB5C0;
extern volatile s32 D_001DB5C8;
extern volatile u32 D_001DB5CC;
extern volatile u32 D_001DB5D0;
extern volatile u32 D_001DB5D4;
extern u32 D_001DB5E4;
extern void _ch3dmaCSC(void);

/**
 * func_00106E60 (_doCSC2)
 *
 * Performs IPU color space conversion (CSC) DMA transfer and processing.
 *
 * @param src_addr Physical source address / buffer pointer
 * @param count    Block count / size parameter
 */
void _doCSC2(u32 src_addr, s32 count) {
    u32 stack_arg[2];
    s32 handler_id;
    s32 adj_count = count - 0x3ff;
    u32 block_shift = (u32)adj_count << 6;

    D_001DB5CC = (src_addr + ((u32)adj_count << 10)) & 0x0fffffff;
    D_001DB5D4 = 0x3ff;
    D_001DB5C8 = 0;
    D_001DB5D0 = 0xffc0;
    D_001DB5C0 = 0;

    /* Wait for IPU_CTRL ready (bit 31 clear) */
    while (*(volatile s32 *)0x10002010 < 0) {
    }

    handler_id = AddDmacHandler(3, (void *)0x00106DA8, 0);

    *(volatile u32 *)0x1000E010 = 8; /* DMAC_STAT */
    EnableDmac(3);

    *(volatile u32 *)0x1000B010 = src_addr & 0x0fffffff; /* D3_MADR */
    *(volatile u32 *)0x1000B020 = block_shift;            /* D3_QWC */
    *(volatile u32 *)0x1000B000 = 0x100;                  /* D3_CHCR */
    *(volatile u32 *)0x10002000 = (u32)adj_count | 0x70000000; /* IPU_CMD */

    stack_arg[0] = 4;
    _dispatchMpegCallback(D_001DB5E4, stack_arg);

    while (D_001DB5C8 < 2) {
    }

    if (D_001DB5C0 != 0) {
        _Error(0x001E6148);
    }

    /* Wait for IPU_CTRL ready (bit 31 clear) */
    while (*(volatile s32 *)0x10002010 < 0) {
    }

    DisableDmac(3);
    RemoveDmacHandler(3, handler_id);
}
