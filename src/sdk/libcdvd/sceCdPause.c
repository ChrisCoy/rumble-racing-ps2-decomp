/* @orig func_00110FA0 0x00110FA0 */
#include "ps2types.h"

extern volatile s32 D_001DBFF8;
extern volatile s32 D_001DC004;
extern volatile s32 D_001DC038;
extern s32 sceCdNcmdDiskReady(void);
extern s32 sceCd_ncmd_lock_and_bind(s32 arg0);
extern s32 sceSifCallRpc(void *cd, u32 fno, u32 mode, void *send, u32 ssize, void *recv, u32 rsize, void *end_func, void *end_param);
extern s32 SignalSema(s32 sema);

s32 sceCdPause(void)
{
    if (sceCdNcmdDiskReady() == 6) {
        return 0;
    }
    if (sceCd_ncmd_lock_and_bind(0x0c) == 0) {
        return 0;
    }
    D_001DC038 = 7;
    D_001DC004 = 1;
    if (sceSifCallRpc((void *)0x001FA700, 8u, 1u, NULL, 0u, NULL, 0u, (void *)0x0010F968, (void *)&D_001DC038) >= 0) {
        return 1;
    }
    D_001DC038 = 0;
    D_001DC004 = 0;
    SignalSema(D_001DBFF8);
    return 0;
}
