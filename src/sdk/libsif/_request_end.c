/* @orig func_0010C080 0x0010C080 */
#include "ps2types.h"

/* Forward declarations of external functions */
extern void iSignalSema(s32);
extern void sceSif_rpc_clear_busy(u32);

struct RequestTarget {
    u32 unk_00;         /* 0x00 */
    u32 unk_04;         /* 0x04 */
    s32 sema_id;        /* 0x08 */
    u32 unk_0c;         /* 0x0C */
    u32 unk_10;         /* 0x10 */
    u32 unk_14;         /* 0x14 */
    u32 unk_18;         /* 0x18 */
    void (*callback)(u32); /* 0x1C */
    u32 callback_arg;   /* 0x20 */
    u32 unk_24;         /* 0x24 */
};

struct Request {
    u8 pad[0x1C];
    struct RequestTarget *target; /* 0x1C */
    u32 type;                     /* 0x20 */
    u32 val_24;                   /* 0x24 */
    u32 val_28;                   /* 0x28 */
    u32 val_2C;                   /* 0x2C */
};

/*
 * func_0010C080 (_request_end)
 *
 * Completes an asynchronous request. Depending on request type:
 *  - 0x8000000A: invokes a callback if present
 *  - 0x80000009: stores values from request into the target
 * Signals semaphore if sema_id >= 0, cleans up via func_0010BFF0, and clears target unk_00.
 */
void _request_end(struct Request *req)
{
    struct RequestTarget *target;
    u32 type = req->type;

    if (type == 0x8000000AU) {
        target = req->target;
        if (target->callback != NULL) {
            target->callback(target->callback_arg);
            target = req->target;
        }
    } else if (type == 0x80000009U) {
        target = req->target;
        target->unk_24 = req->val_24;
        target->unk_14 = req->val_28;
        target->unk_18 = req->val_2C;
    } else {
        target = req->target;
    }

    if (target->sema_id >= 0) {
        iSignalSema(target->sema_id);
    }

    sceSif_rpc_clear_busy(target->unk_00);
    target->unk_00 = 0;
}
