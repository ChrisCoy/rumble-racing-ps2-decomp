/* @orig func_001117B0 0x001117B0 */
#include "ps2types.h"

/* Extern declarations */
extern s32 sceCd_scmd_lock_and_bind(s32 cmd);
extern s32 sceSifCallRpc(u32 addr, s32 code, s32 arg2, s32 arg3, s32 arg4, void *buf, s32 size, s32 arg7, s32);
extern s32 SignalSema(s32 sema);

extern s32 D_001DC038;
extern s32 D_001DBFFC;
extern u8 D_001FB440[];
extern u8 D_001FB860[];

/**
 * sceCdBreak - Halts current CD/DVD operation.
 * Address: 0x001117B0
 */
s32 sceCdBreak(void) {
    if (sceCd_scmd_lock_and_bind(0x1e) == 0) {
        return 0;
    }

    D_001DC038 = 8;

    if (sceSifCallRpc((u32)D_001FB860, 0x16, 0, 0, 0, D_001FB440, 4, 0, 0) < 0) {
        SignalSema(D_001DBFFC);
        D_001DC038 = 0;
        return 0;
    }

    D_001DC038 = 0;
    SignalSema(D_001DBFFC);
    return *(s32 *)((u32)D_001FB440 | 0x20000000);
}
