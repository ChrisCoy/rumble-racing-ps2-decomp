/* @orig func_0010C340 0x0010C340 */
#include "ps2types.h"

typedef struct RpcPacketRing RpcPacketRing;

typedef struct RpcClient {
    u8 pad_00[0x14];
    u32 unk_14;
    u8 pad_18[4];
    u32 unk_1c;
    u32 unk_20;
} RpcClient;

typedef struct RpcPacket {
    u8 pad_00[0x14];
    u32 unk_14;
    u8 pad_18[4];
    u32 unk_1c;
    u32 cmd;
    struct RpcServer *server;
    u32 server_unk8;
    u32 server_unk14;
} RpcPacket;

typedef struct RpcServer {
    u8 pad_00[8];
    u32 unk_08;
    u8 pad_0c[8];
    u32 unk_14;
} RpcServer;

extern void *_sceRpcGetFPacket(RpcPacketRing *ring);
extern RpcServer *_search_svdata(u32 id, RpcPacketRing *ring);
extern void isceSifSendCmd(u32 cmd, void *pkt, u32 size, u32 arg3, u32 arg4, u32 arg5);

/*
 * _request_bind:
 * Allocates a packet from the ring, initializes header/routing fields from the client,
 * searches for the bound server by ID, populates server reference fields (or clears them),
 * and dispatches the packet via func_0010BB50.
 */
void _request_bind(RpcClient *client, RpcPacketRing *ring) {
    RpcPacket *pkt;
    RpcServer *server;

    pkt = (RpcPacket *)_sceRpcGetFPacket(ring);
    pkt->unk_1c = client->unk_1c;
    pkt->unk_14 = client->unk_14;
    pkt->cmd = 0x80000009;

    server = _search_svdata(client->unk_20, ring);
    if (server != NULL) {
        pkt->server = server;
        pkt->server_unk8 = server->unk_08;
        pkt->server_unk14 = server->unk_14;
    } else {
        pkt->server = NULL;
        pkt->server_unk8 = 0;
        pkt->server_unk14 = 0;
    }

    isceSifSendCmd(0x80000008, pkt, 0x40, 0, 0, 0);
}
