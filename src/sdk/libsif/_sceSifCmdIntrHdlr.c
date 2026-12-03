/* @orig func_0010BB90 0x0010BB90 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void isceSifSetDChain(void); /* isceSifSetDChain */

/*
 * SifCmd handler table entries and system data
 */
typedef void (*SifCmdHandler)(void *, void *);

typedef struct SifCmdHandlerData {
    SifCmdHandler func;
    void *data;
} SifCmdHandlerData;

typedef struct SifCmdControl {
    u8 *packet_buf;
    u8 _pad[8];
    SifCmdHandlerData *sys_handlers;
    s32 sys_handler_max;
    SifCmdHandlerData *usr_handlers;
    s32 usr_handler_max;
} SifCmdControl;

extern SifCmdControl D_001F7518;

/*
 * func_0010BB90: _sceSifCmdIntrHdlr
 * SIF Command interrupt handler: copies incoming SIF command packets from
 * the hardware/DMA buffer into a local buffer, clears the pending packet header,
 * triggers isceSifSetDChain(), and dispatches to either a system or user handler.
 */
s32 _sceSifCmdIntrHdlr(void) {
    u128 packet_data[7]; /* 0x70-byte stack packet buffer at $sp */
    u8 *src;
    u32 packet_size;
    s32 qwc;
    s32 cid;

    /* EI (Enable Interrupts) */
    __asm__ volatile(".word 0x42000038");

    src = D_001F7518.packet_buf;
    packet_size = *(u8 *)src;

    if (packet_size != 0) {
        /*
         * Clear packet size in source buffer and calculate quadword count:
         * qwc = (packet_size + 15) / 16
         */
        *(u8 *)src = 0;
        qwc = (s32)(packet_size + 15) >> 4;

        if (qwc > 0) {
            u128 *dst_qwc = packet_data;
            u128 *src_qwc = (u128 *)src;
            s32 count = qwc;

            do {
                *dst_qwc++ = *src_qwc++;
                count--;
            } while (count != 0);
        }

        isceSifSetDChain();

        /*
         * cid is located at offset 8 in the packet header (2nd 32-bit word of 2nd u64)
         */
        cid = *(s32 *)((u8 *)packet_data + 8);

        if (cid < 0) {
            s32 sys_cid = cid & 0x7FFFFFFF;
            if (sys_cid < D_001F7518.sys_handler_max) {
                SifCmdHandlerData *hdlr = &D_001F7518.sys_handlers[sys_cid];
                if (hdlr->func != NULL) {
                    hdlr->func(packet_data, hdlr->data);
                }
            }
        } else {
            if (cid < D_001F7518.usr_handler_max) {
                SifCmdHandlerData *hdlr = &D_001F7518.usr_handlers[cid];
                if (hdlr->func != NULL) {
                    hdlr->func(packet_data, hdlr->data);
                }
            }
        }

        __asm__ volatile(".word 0x0000000f\n\t" ".word 0x42000038");
    }

    return 0;
}
