/* @orig func_00111A50 0x00111A50 */
#include "ps2types.h"

/*
 * func_00111A50 (_sceCdRI)
 *
 * Reads CD/DVD drive initialization/ROM information.
 * Acquires a lock/resource via func_00111160(4), sends a command via func_0010C5C0,
 * and if successful, copies an 8-byte value (unaligned ldl/ldr to sdl/sdr) into param_1,
 * a 4-byte value into param_2, releases the semaphore via func_001093C0, and returns
 * the status code. On error or failure to acquire, releases resources and returns 0.
 */

extern s32 sceCd_scmd_lock_and_bind(s32);
extern s32 sceSifCallRpc(u32, s32, s32, s32, s32, u32, s32, s32, s32);
extern s32 SignalSema(s32);

extern s32 D_001DBFFC;
extern u8 D_001FB440[];
extern u8 D_001FB860[];

s32 _sceCdRI(u64 *param_1, u32 *param_2) {
    u32 base;

    if (sceCd_scmd_lock_and_bind(4) == 0) {
        return 0;
    }

    base = (u32)D_001FB440;

    if (sceSifCallRpc((u32)D_001FB860, 6, 0, 0, 0, base, 0x10, 0, 0) < 0) {
        SignalSema(D_001DBFFC);
        return 0;
    }

    *param_1 = *(u64 *)(base | 0x20000008);
    *param_2 = *(u32 *)(base | 0x20000004);

    {
        s32 ret = *(s32 *)(base | 0x20000000);
        SignalSema(D_001DBFFC);
        return ret;
    }
}
