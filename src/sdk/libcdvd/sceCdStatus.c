/* @orig func_00111900 0x00111900 */
#include "ps2types.h"

extern volatile s32 D_001DBFE8;
extern volatile s32 D_001DBFFC;
extern s32 sceCd_scmd_lock_and_bind(s32 param_1);
extern s32 sceSifCallRpc(void *cd, u32 fno, u32 mode, void *send, u32 ssize, void *recv, u32 rsize, void *end_func, void *end_param);
extern s32 SignalSema(s32 sema);
extern s32 printf(const char *fmt, ...);

s32 sceCdStatus(void)
{
    s32 res;
    if (sceCd_scmd_lock_and_bind(2) == 0) {
        return -1;
    }
    if (sceSifCallRpc((void *)0x001FB860, 0x0cu, 0u, NULL, 0u, (void *)0x001FB440, 4u, NULL, NULL) < 0) {
        SignalSema(D_001DBFFC);
        return -1;
    }
    res = *(volatile s32 *)0x201FB440u;
    SignalSema(D_001DBFFC);
    if (D_001DBFE8 >= 2) {
        printf((const char *)0x001E6958);
    }
    return res;
}
