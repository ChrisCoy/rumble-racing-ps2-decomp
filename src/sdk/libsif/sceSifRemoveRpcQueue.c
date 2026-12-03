/* @orig func_0010C990 0x0010C990 */
#include "ps2types.h"
void *sceSifRemoveRpcQueue(void *queue) {
    u8 **head = (u8 **)(0x001F8EC0u + 0x28u);
    u8 *cur;
    ps2_di();
    cur = *head;
    if (cur == (u8 *)queue) {
        *head = *(u8 **)(cur + 0x14);
    } else if (cur != (u8 *)0) {
        while (cur != (u8 *)0) {
            u8 *next = *(u8 **)(cur + 0x14);
            if (next == (u8 *)queue) {
                *(u8 **)(cur + 0x14) = *(u8 **)((u8 *)queue + 0x14);
                break;
            }
            cur = next;
        }
    }
    ps2_ei();
    return cur;
}
