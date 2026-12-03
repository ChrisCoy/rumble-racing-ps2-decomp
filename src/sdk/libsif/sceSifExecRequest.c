/* @orig func_0010CA68 0x0010CA68 */
#include "ps2types.h"

/*
 * Struct definitions based on PS2 SDK SifRpc / SifDma:
 * SifRpcClientData:
 *   0x00: SifRpcDataQueue *rpcdq
 *   0x04: SifRpcFunc func / end_func
 *   0x08: void *buff
 *   0x0C: int size
 *   0x10: void *rbuff
 *   0x14: int rsize
 *   0x18: int fno
 *   0x1C: void *server
 *   0x20: void *pkt / packet ring
 *   0x24: void *arg
 *   0x28: void *dest
 *   0x2C: int dest_size
 *   0x30: int mode
 *   0x34: int flags
 */

typedef struct SifDmaTransfer {
    void *src;
    void *dest;
    int size;
    int attr;
} SifDmaTransfer;

typedef struct SifRpcPacket {
    u32 unk00[4];
    u32 unk10;
    u32 unk14;
    u32 unk18;
    void *server;
    u32 mode_id;
    u32 unk24[7];
} SifRpcPacket;

typedef struct SifRpcClientData {
    void *rpcdq;
    void *(*func)(void *, void *, int);
    void *buff;
    int size;
    void *rbuff;
    int rsize;
    int fno;
    void *server;
    void *pkt;
    void *arg;
    void *dest;
    int dest_size;
    int mode;
    int flags;
} SifRpcClientData;

typedef struct RpcPacketRing RpcPacketRing;

extern void *_sceRpcGetFPacket(RpcPacketRing *ring);
extern void *_sceRpcGetFPacket2(RpcPacketRing *ring, u32 flag);
extern void sceSifWriteBackDCache(void *ptr, ...);
extern s32 sceSifSendCmd(u32 cmd, void *pkt, s32 size, void *src, void *dest, s32 dest_size);
extern s32 sceSifSetDma(SifDmaTransfer *dma, s32 count);

/*
 * func_0010CA68 - sceSifExecRequest
 * Executes an RPC request via SIF DMA or SIF command.
 */
void sceSifExecRequest(SifRpcClientData *client) {
    void *ret_buff;
    s32 dest_size;
    SifRpcPacket *pkt;
    SifDmaTransfer dmat[2];
    s32 dmat_count;
    u32 status;
    volatile s32 delay;

    dest_size = 0;
    ret_buff = client->func(client->arg, client->buff, client->size);
    if (ret_buff != NULL) {
        dest_size = client->dest_size;
    }

    if (client->size > 0) {
        sceSifWriteBackDCache(client->buff);
    }
    if (dest_size > 0) {
        sceSifWriteBackDCache(ret_buff, dest_size);
    }

    do {
        __asm__ volatile(".word 0x42000039");
        __asm__ volatile(".word 0x0000000f");
        __asm__ volatile("mfc0 %0, $12" : "=r"(status));
    } while (status & 0x10000);

    if ((client->flags & 4) == 0) {
        pkt = (SifRpcPacket *)_sceRpcGetFPacket((RpcPacketRing *)0x1F8EC0);
    } else {
        pkt = (SifRpcPacket *)_sceRpcGetFPacket2((RpcPacketRing *)0x1F8EC0, (u32)client->flags >> 16);
    }

    __asm__ volatile(".word 0x42000038");

    pkt->mode_id = 0x8000000A;
    pkt->server = client->server;

    if (client->mode == 0) {
        pkt->unk18 = 0;
        pkt->unk10 = 0;
        dmat_count = 0;

        if (dest_size > 0) {
            dmat[0].src = ret_buff;
            dmat[0].dest = client->dest;
            dmat[0].size = dest_size;
            dmat[0].attr = 0;
            dmat_count = 1;
        }

        dmat[dmat_count].src = pkt;
        dmat[dmat_count].dest = client->pkt;
        dmat[dmat_count].size = 0x40;
        dmat[dmat_count].attr = 0;
        dmat_count++;

        while (sceSifSetDma(dmat, dmat_count) == 0) {
            delay = 0x100000;
            while (--delay != -1) {
            }
        }
    } else {
        while (sceSifSendCmd(0x80000008, pkt, 0x40, ret_buff, client->dest, dest_size) == 0) {
        }
    }
}
