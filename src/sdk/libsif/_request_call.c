/* @orig func_0010C530 0x0010C530 */
#include "ps2types.h"

extern void iWakeupThread(s32 sema_id); /* func_0010A310 */

/*
 * Links an RPC request's internal item into the queue/list of its container
 * struct, populates item fields, and triggers func_0010A310 if ready.
 */
void _request_call(u8 *req) {
    u32 *item = *(u32 **)(req + 0x34);
    u32 *container = *(u32 **)((u8 *)item + 0x40);
    u32 *tail;

    if (container[3] == 0) {
        container[3] = (u32)item;
    } else {
        tail = (u32 *)container[4];
        *(u32 **)((u8 *)tail + 0x3C) = item;
    }
    container[4] = (u32)item;

    item[8] = *(u32 *)(req + 0x14);
    item[7] = *(u32 *)(req + 0x1C);
    item[9] = *(u32 *)(req + 0x20);
    item[3] = *(u32 *)(req + 0x24);
    item[10] = *(u32 *)(req + 0x28);
    item[11] = *(u32 *)(req + 0x2C);
    item[12] = *(u32 *)(req + 0x30);
    item[13] = *(u32 *)(req + 0x10);

    if ((s32)container[0] >= 0 && container[1] == 0) {
        iWakeupThread((s32)container[0]);
    }
}
