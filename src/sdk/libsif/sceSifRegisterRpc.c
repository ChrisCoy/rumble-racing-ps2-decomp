/* @orig func_0010C880 0x0010C880 */
#include "ps2types.h"
void sceSifRegisterRpc(void *sd, u32 sid, void *func, void *buf, void *cfunc, void *cbuf, void *qd) {
    u8 *s = (u8 *)sd;
    u8 *q = (u8 *)qd;
    u8 *cur;
    ps2_di();
    *(u32 *)(s + 0x3c) = 0;
    *(u32 *)(s + 0x38) = 0;
    *(u32 *)(s + 0x00) = sid;
    *(void **)(s + 0x04) = func;
    *(void **)(s + 0x08) = buf;
    *(void **)(s + 0x10) = cfunc;
    *(void **)(s + 0x14) = cbuf;
    *(void **)(s + 0x40) = qd;
    cur = *(u8 **)(q + 8);
    if (cur == (u8 *)0) {
        *(u8 **)(q + 8) = s;
    } else {
        while (*(u8 **)(cur + 0x38) != (u8 *)0) {
            cur = *(u8 **)(cur + 0x38);
        }
        *(u8 **)(cur + 0x38) = s;
    }
    ps2_ei();
}
