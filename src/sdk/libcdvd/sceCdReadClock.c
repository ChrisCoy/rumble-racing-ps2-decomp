/* @orig func_00111D90 0x00111D90 */
#include "ps2types.h"

/* Forward declaration / target definition first */
s32 sceCdReadClock(u8 *param_1);

/* Callee declarations */
extern s32 SignalSema(s32 sema_id);
extern s32 sceSifCallRpc(u32 a0, s32 a1, s32 a2, s32 a3, s32 t0, void *t1, s32 t2, s32 t3, s32);
extern s32 sceCd_scmd_lock_and_bind(s32 mode);
extern void printf(const char *msg);

/* Globals resolved at link time */
extern s32 D_001DBFE8;
extern s32 D_001DBFFC;
extern u8 D_001FB440[];

/*
 * func_00111D90 (sceCdReadClock)
 * Reads the PS2 RTC/clock via the SIF / CDVD subsystem.
 */
s32 sceCdReadClock(u8 *param_1)
{
    u8 *uncached_buf;
    u64 data;
    s32 ret;

    if (sceCd_scmd_lock_and_bind(15) == 0) {
        return 0;
    }

    if (D_001DBFE8 > 0) {
        printf((const char *)0x001E6968);
    }

    if (sceSifCallRpc(0x001FB860, 1, 0, 0, 0, D_001FB440, 16, 0, 0) < 0) {
        SignalSema(D_001DBFFC);
        return 0;
    }

    /* Uncached mirror (0x20000000 | addr) access to read buffer */
    uncached_buf = (u8 *)((u32)D_001FB440 | 0x20000000);

    /* Unaligned 64-bit load/store (ldl/ldr -> sdl/sdr) from buffer + 4 to param_1 */
    __builtin_memcpy(&data, uncached_buf + 4, sizeof(u64));
    __builtin_memcpy(param_1, &data, sizeof(u64));

    if (D_001DBFE8 > 0) {
        printf((const char *)0x001E6988);
    }

    ret = *(s32 *)uncached_buf;
    SignalSema(D_001DBFFC);

    return ret;
}
