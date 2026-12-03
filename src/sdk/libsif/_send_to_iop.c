/* @orig func_0010E510 0x0010E510 */
#include "ps2types.h"

/*
 * Struct representing SifDmaTransfer data placed on the stack (size 0x10)
 */
struct SifDmaTransfer {
    void *src;
    u32 dest;
    s32 size;
    s32 attr;
};

/*
 * Struct matching the 0x1c-sized records at 0x001FA090:
 * 0x001FA090 + param_1 * 0x70 + param_2 * 0x1c
 *   +0x04: ptr to packet buffer / counter
 *   +0x08: iop destination base address
 *   +0x0c: dma id / status
 */
struct IopChannel {
    u32 unk00;
    u32 *data;
    u32 iop_dest;
    s32 dma_id;
    u32 unk10;
    u32 unk14;
    u32 unk18;
};

extern s32 sceSifDmaStat(s32 dma_id);                       /* sceSifDmaStat */
extern s32 sceSifSetDma(struct SifDmaTransfer *dma, s32 count); /* sceSifSetDma */
extern void SyncDCache(void *src, void *dest);
extern void printf(const char *msg);

extern u32 D_001DBFA4;
extern const char D_001E6590[];
extern struct IopChannel D_001FA090[][4];

/*
 * _send_to_iop
 * Checks DMA status on an IOP channel and initiates a transfer if ready.
 */
void _send_to_iop(s32 param_1, s32 param_2) {
    struct IopChannel *chan;
    struct SifDmaTransfer dma;
    u32 *data;
    u32 count;
    s32 dma_id;

    chan = &D_001FA090[param_1][param_2];
    data = chan->data;

    if (sceSifDmaStat(chan->dma_id) < 0) {
        count = *data + 1;
        *data = count;
        SyncDCache(data, (u8 *)data + 0x20);

        dma.src = data;
        dma.dest = chan->iop_dest + ((count & 1) << 5);
        dma.size = 0x20;
        dma.attr = 0;

        dma_id = sceSifSetDma(&dma, 1);
        if (dma_id == 0) {
            if (D_001DBFA4 != 0) {
                printf(D_001E6590);
            }
        }
        chan->dma_id = dma_id;
    } else if (D_001DBFA4 != 0) {
        printf(D_001E6590);
    }
}
