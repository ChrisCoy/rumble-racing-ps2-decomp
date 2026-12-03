#include "ps2types.h"

extern void sceSifSendCmd(u32 cid, void *pkt, s32 len, s32 src, s32 dst, s32 size);
extern void isceSifSendCmd(u32 cid, void *pkt, s32 len, s32 src, s32 dst, s32 size);

/* Sends the 0x18-byte SIF init command (0x80000001) in thread or interrupt context. */
void iop_sif_send_init_cmd(u32 arg0, u32 arg1, s32 is_interrupt)
{
    GP32(0x1AA0) = arg0;
    GP32(0x1AA4) = arg1;
    if (is_interrupt != 0) {
        isceSifSendCmd(0x80000001, (void *)(ps2_gp + 0x1A90), 0x18, 0, 0, 0);
    } else {
        sceSifSendCmd(0x80000001, (void *)(ps2_gp + 0x1A90), 0x18, 0, 0, 0);
    }
}
