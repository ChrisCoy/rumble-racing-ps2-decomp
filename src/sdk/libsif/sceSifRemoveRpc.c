/* @orig func_0010C910 0x0010C910 */
#include "ps2types.h"
void *sceSifRemoveRpc(void *node, void *queue) {
    u8 *q = (u8 *)queue;
    u8 *cur = *(u8 **)(q + 8);
    ps2_di();
    if (cur == (u8 *)node) {
        *(u8 **)(q + 8) = *(u8 **)(cur + 0x38);
    } else if (cur != (u8 *)0) {
        while (cur != (u8 *)0) {
            u8 *next = *(u8 **)(cur + 0x38);
            if (next == (u8 *)node) {
                *(u8 **)(cur + 0x38) = *(u8 **)((u8 *)node + 0x38);
                break;
            }
            cur = next;
        }
    }
    ps2_ei();
    return cur;
}
