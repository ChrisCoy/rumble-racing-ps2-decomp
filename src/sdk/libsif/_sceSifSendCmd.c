/* @orig func_0010B9D8 0x0010B9D8 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u32 sceSifSetDma(void *dma_data, s32 count);
extern u32 isceSifSetDma(void *dma_data, s32 count);
extern void sceSifWriteBackDCache(void *data, s32 size);

/* Global DMA address / data resolved at link time */
extern u32 D_001F7520;

typedef struct SifDmaData {
    void *data;
    u32 addr;
    u32 size;
    u32 mode;
} SifDmaData;

typedef struct SifCmdHeader {
    u32 opt;
    u32 size;
    u32 dest;
} SifCmdHeader;

/*
 * func_0010B9D8 (_sceSifSendCmd)
 *
 * Sends a SIF command packet over DMA. Prepares DMA transfer descriptors
 * for optional payload and the packet header, calls cache/sync operations,
 * and initiates DMA transfer via sceSifSetDma / isceSifSetDma depending on flags.
 */
u32 _sceSifSendCmd(u32 fno, u32 flags, void *header_buf, s32 packet_size,
                  void *src, u32 dest, s32 size)
{
    SifDmaData dma[2];
    s32 count;
    u32 *hdr = (u32 *)header_buf;

    if ((u32)(packet_size - 0x10) >= 0x61) {
        return 0;
    }

    count = 0;
    if (size > 0) {
        count = 1;
        hdr[0] = (hdr[0] & 0xFF) | ((u32)size << 8);
        hdr[1] = dest;

        dma[0].data = src;
        dma[0].addr = dest;
        dma[0].size = size;
        dma[0].mode = 0;

        if (flags & 4) {
            sceSifWriteBackDCache(dma[0].data, dma[0].size);
        }
    } else {
        hdr[0] = hdr[0] & 0xFF;
        hdr[1] = 0;
    }

    dma[count].data = header_buf;
    dma[count].addr = D_001F7520;
    dma[count].size = packet_size;
    dma[count].mode = 0x44;

    hdr[2] = fno;
    *(u8 *)header_buf = (u8)packet_size;

    sceSifWriteBackDCache(header_buf, packet_size);
    count++;

    if (flags & 1) {
        return isceSifSetDma(dma, count);
    } else {
        return sceSifSetDma(dma, count);
    }
}
