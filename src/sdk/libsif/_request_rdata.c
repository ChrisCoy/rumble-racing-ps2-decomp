/* @orig func_0010C138 0x0010C138 */
#include "ps2types.h"
/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")


extern void *_sceRpcGetFPacket(void *ring);
extern s32 isceSifSendCmd(u32 cmd, void *pkt, s32 size, void *src, void *dest, s32 nbytes);

typedef struct RDataRequest {
    u8 pad_00[0x14];
    u32 unk_14;
    u32 pad_18;
    u32 unk_1c;
    void *src;
    void *dest;
    s32 size;
} RDataRequest;

typedef struct RDataPacket {
    u8 pad_00[0x14];
    u32 unk_14;
    u32 pad_18;
    u32 unk_1c;
    u32 cmd;
} RDataPacket;

/* _request_rdata: dequeues a packet from ring and forwards DMA request via isceSifSendCmd. */
void _request_rdata(RDataRequest *req, void *ring) {
    RDataPacket *pkt = (RDataPacket *)_sceRpcGetFPacket(ring);
    pkt->unk_14 = req->unk_14;
    pkt->unk_1c = req->unk_1c;
    pkt->cmd = 0x8000000C;
    isceSifSendCmd(0x80000008, pkt, 0x40, req->src, req->dest, req->size);
}
