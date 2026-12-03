/* @orig func_0011B350 0x0011B350 */
#include "ps2types.h"

struct PrintBuf {
    u32 unk0;
    u32 unk4;
    s32 len;
};

extern s32 __sfvwrite(void *arg0, struct PrintBuf *buf);

/*
 * func_0011B350 (__sprint)
 *
 * Flushes/prints a buffer if it has content (len != 0).
 * Clears buffer pointers/length afterwards. Returns 0 if empty,
 * or the return value of func_00118318.
 */
s32 __sprint(void *arg0, struct PrintBuf *buf) {
    s32 ret;

    if (buf->len == 0) {
        ret = 0;
        buf->unk4 = 0;
    } else {
        ret = __sfvwrite(arg0, buf);
        buf->unk4 = 0;
        buf->len = 0;
    }

    return ret;
}
