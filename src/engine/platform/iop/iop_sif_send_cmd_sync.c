#include "ps2types.h"

extern s32 FlushCache(s32 mode);
extern s32 iFlushCache(s32 mode);
extern s32 sceSifDmaStat(s32 dma_id);
extern s32 isceSifDmaStat(s32 dma_id);
extern s32 sceSifSendCmd(void *cid, s32 pkt, s32 len, s32 src, s32 dst, s32 size);
extern s32 isceSifSendCmd(void *cid, s32 pkt, s32 len, s32 src, s32 dst, s32 size);

/*
 * Flushes DCache, sends a SIF command/DMA transfer (in thread or interrupt
 * context), and optionally busy-waits until the SIF DMA finishes.
 */
s32 iop_sif_send_cmd_sync(void *cid, s32 pkt, s32 len, s32 src, s32 dst, s32 size,
                          s32 wait, s32 is_interrupt)
{
    s32 dma_id;

    if (is_interrupt) {
        iFlushCache(0);
        dma_id = isceSifSendCmd(cid, pkt, len, src, dst, size);
    } else {
        FlushCache(0);
        dma_id = sceSifSendCmd(cid, pkt, len, src, dst, size);
    }

    if (wait != 0) {
        if (is_interrupt) {
            while (isceSifDmaStat(dma_id) >= 0) {
                ;
            }
        } else {
            while (sceSifDmaStat(dma_id) >= 0) {
                ;
            }
        }
    }

    return dma_id;
}
