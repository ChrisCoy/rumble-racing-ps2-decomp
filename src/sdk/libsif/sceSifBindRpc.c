/* @orig func_0010C3F0 0x0010C3F0 */
#include "ps2types.h"

/*
 * Standard PS2 SDK sceSifBindRpc implementation.
 * Binds an RPC client to an RPC server, setting up client/packet structures
 * and optionally creating a semaphore to wait synchronously for completion.
 */

struct SemaParam {
    s32 current;
    s32 max;
    s32 init;
    s32 wait_threads;
    u32 attr;
    u32 option;
};

typedef struct SifRpcClientData {
    void *packet;       /* 0x00 */
    s32 server_id;      /* 0x04 */
    s32 sema;           /* 0x08 */
    u32 padding[1];     /* 0x0C */
    u32 unk10;          /* 0x10 */
    u32 padding2[4];    /* 0x14 - 0x20 */
    u32 unk24;          /* 0x24 */
} SifRpcClientData;

typedef struct SifRpcPkt {
    u8 pad[0x14];
    struct SifRpcPkt *self; /* 0x14 */
    s32 server_id;          /* 0x18 */
    SifRpcClientData *client;/* 0x1c */
    u32 rpc_id;             /* 0x20 */
} SifRpcPkt;

extern void *_sceRpcGetPacket(u32 size);
extern void sceSif_rpc_clear_busy(void *pkt);
extern s32 CreateSema(struct SemaParam *param);
extern s32 DeleteSema(s32 sema);
extern s32 WaitSema(s32 sema);
extern s32 sceSifSendCmd(u32 cmd, void *pkt, s32 size, s32 arg3, s32 arg4, s32 arg5);

s32 sceSifBindRpc(SifRpcClientData *client, u32 rpc_id, u32 mode) {
    SifRpcPkt *pkt;
    struct SemaParam sema;

    client->unk10 = 0;
    client->unk24 = 0;

    pkt = (SifRpcPkt *)_sceRpcGetPacket(0x1F8EC0);
    if (!pkt) {
        return -1;
    }

    client->packet = pkt;
    client->server_id = pkt->server_id;
    pkt->rpc_id = rpc_id;
    pkt->self = pkt;
    pkt->client = client;

    if (!(mode & 1)) {
        sema.max = 1;
        sema.init = 0;
        client->sema = CreateSema(&sema);
        if (client->sema < 0) {
            sceSif_rpc_clear_busy(pkt);
            return -3;
        }

        if (sceSifSendCmd(0x80000009, pkt, 0x40, 0, 0, 0) == 0) {
            sceSif_rpc_clear_busy(pkt);
            DeleteSema(client->sema);
            return -2;
        }

        WaitSema(client->sema);
        DeleteSema(client->sema);
        return 0;
    } else {
        client->sema = -1;
        if (sceSifSendCmd(0x80000009, pkt, 0x40, 0, 0, 0) == 0) {
            sceSif_rpc_clear_busy(pkt);
            return -2;
        }
        return 0;
    }
}
