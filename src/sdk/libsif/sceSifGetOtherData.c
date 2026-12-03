/* @orig func_0010C198 0x0010C198 */
#include "ps2types.h"

/*
 * sceSifGetOtherData (func_0010C198)
 *
 * Requests transfer of data from IOP to EE or other subsystem via SIF DMA.
 * Allocates a packet buffer via func_0010BF48, sets up transfer descriptors,
 * and either waits synchronously on a semaphore (mode & 1 == 0) or returns
 * immediately for asynchronous transfers (mode & 1 != 0).
 */

typedef struct SifRpcData {
    void *pData;
    s32 pid;
    s32 sema;
} SifRpcData;

typedef struct SifOtherDataPacket {
    u8 pad0[0x14];
    struct SifOtherDataPacket *self; /* 0x14 */
    s32 id;                          /* 0x18 */
    SifRpcData *req;                 /* 0x1c */
    void *src;                       /* 0x20 */
    void *dest;                      /* 0x24 */
    s32 size;                        /* 0x28 */
} SifOtherDataPacket;

typedef struct SemaParam {
    s32 count;
    s32 maxCount;
    s32 initCount;
    s32 waitThreads;
    s32 attr;
    s32 option;
} SemaParam;

extern SifOtherDataPacket *_sceRpcGetPacket(s32 size);
extern void sceSif_rpc_clear_busy(SifOtherDataPacket *pkt);
extern s32 sceSifSendCmd(u32 cmd, SifOtherDataPacket *pkt, s32 size, s32 a3, s32 t0, s32 t1);
extern s32 CreateSema(SemaParam *sp); /* CreateSema */
extern s32 DeleteSema(s32 sema);      /* DeleteSema */
extern s32 WaitSema(s32 sema);      /* WaitSema */

s32 sceSifGetOtherData(SifRpcData *req, void *src, void *dest, s32 size, s32 mode) {
    SifOtherDataPacket *pkt;
    SemaParam sema;
    s32 semaId;

    pkt = _sceRpcGetPacket(0x1F8EC0);
    if (pkt == NULL) {
        return -1;
    }

    req->pData = pkt;
    req->pid = pkt->id;
    pkt->src = src;
    pkt->dest = dest;
    pkt->size = size;
    pkt->self = pkt;
    pkt->req = req;

    if ((mode & 1) == 0) {
        sema.maxCount = 1;
        sema.initCount = 0;
        semaId = CreateSema(&sema);
        req->sema = semaId;
        if (semaId < 0) {
            sceSif_rpc_clear_busy(pkt);
            return -3;
        }

        if (sceSifSendCmd(0x8000000C, pkt, 0x40, 0, 0, 0) == 0) {
            sceSif_rpc_clear_busy(pkt);
            DeleteSema(req->sema);
            return -2;
        }

        WaitSema(req->sema);
        DeleteSema(req->sema);
        return 0;
    } else {
        req->sema = -1;
        if (sceSifSendCmd(0x8000000C, pkt, 0x40, 0, 0, 0) != 0) {
            return 0;
        }
        sceSif_rpc_clear_busy(pkt);
        return -2;
    }
}
