/* @orig func_0010CA18 0x0010CA18 */
#include "ps2types.h"

/* sceSifGetNextRequest: Dequeues the next request from a SIF request queue. */
void *sceSifGetNextRequest(void *queue) {
    u8 *q = (u8 *)queue;
    u8 *req = *(u8 **)(q + 0x0c);
    ps2_di();
    if (req != (u8 *)0) {
        *(u32 *)(q + 0x04) = 1;
        *(u8 **)(q + 0x0c) = *(u8 **)(req + 0x3c);
    } else {
        *(u32 *)(q + 0x04) = 0;
    }
    ps2_ei();
    return req;
}
