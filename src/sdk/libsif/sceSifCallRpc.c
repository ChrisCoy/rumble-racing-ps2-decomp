/* @orig func_0010C5C0 0x0010C5C0 */
#include "ps2types.h"

/* Forward declarations of unknown callees */
extern s32 CreateSema(void *sema);
extern s32 DeleteSema(s32 sema_id);
extern s32 WaitSema(s32 sema_id);
extern s32 sceSifSendCmd(u32 cmd, void *packet, s32 size, void *send, s32 send_tag, s32 ssize);
extern void sceSifWriteBackDCache(void *ptr, s32 size);
extern void *_sceRpcGetPacket(s32 size);
extern void sceSif_rpc_clear_busy(void *packet);

struct SemaParam {
    s32 current_count;
    s32 max_count;
    s32 init_count;
    s32 wait_threads;
    u32 attr;
    u32 option;
};

struct RpcClientData {
    void *packet;
    u32 server_data;
    s32 sema;
    u32 unk0C;
    u32 unk10;
    s32 buff_tag;
    u32 unk18;
    void *end_func;
    void *end_param;
    u32 client_data;
};

struct RpcPacket {
    u8 pad[0x14];
    struct RpcPacket *self;
    u32 server_data;
    struct RpcClientData *client;
    u32 fno;
    s32 ssize;
    void *receive;
    s32 rsize;
    s32 async;
    u32 client_data;
};

/*
 * func_0010C5C0 (sceSifCallRpc)
 * Initiates an RPC call to an IOP service, handling cache flushing,
 * packet allocation, synchronization semaphore, and command transmission.
 */
s32 sceSifCallRpc(struct RpcClientData *cd, u32 fno, u32 mode, void *send,
                  s32 ssize, void *receive, s32 rsize, void *end_func, void *end_param) {
    struct RpcPacket *packet;
    struct SemaParam sema;
    s32 sema_id;

    packet = (struct RpcPacket *)_sceRpcGetPacket(0x1F8EC0);
    if (packet == NULL) {
        return -1;
    }

    cd->end_param = end_param;
    cd->packet = packet;
    cd->server_data = packet->server_data;
    cd->end_func = end_func;

    packet->fno = fno;
    packet->ssize = ssize;
    packet->receive = receive;
    packet->rsize = rsize;
    packet->self = packet;
    packet->client = cd;
    packet->client_data = cd->client_data;

    if ((mode & 2) == 0) {
        if (send == receive) {
            s32 size = rsize;
            if (ssize >= rsize) {
                size = ssize;
            }
            sceSifWriteBackDCache(send, size);
        } else {
            if (ssize > 0) {
                sceSifWriteBackDCache(send, ssize);
            }
            if (rsize > 0) {
                sceSifWriteBackDCache(receive, rsize);
            }
        }
    }

    if ((mode & 1) == 0) {
        sema.init_count = 0;
        sema.max_count = 1;
        sema_id = CreateSema(&sema);
        cd->sema = sema_id;
        if (sema_id < 0) {
            sceSif_rpc_clear_busy(packet);
            return -3;
        }

        packet->async = 1;
        if (sceSifSendCmd(0x8000000A, packet, 0x40, send, cd->buff_tag, ssize) != 0) {
            WaitSema(cd->sema);
            DeleteSema(cd->sema);
            return 0;
        }

        DeleteSema(cd->sema);
    } else {
        if (end_func != NULL) {
            packet->async = 1;
        } else {
            packet->async = 0;
        }

        cd->sema = -1;
        if (sceSifSendCmd(0x8000000A, packet, 0x40, send, cd->buff_tag, ssize) != 0) {
            return 0;
        }
    }

    sceSif_rpc_clear_busy(packet);
    return -2;
}
