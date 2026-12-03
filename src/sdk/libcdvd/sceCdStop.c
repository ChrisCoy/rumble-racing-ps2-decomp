/* @orig func_00110EF0 0x00110EF0 */
#include "ps2types.h"

/*
 * Callee declarations:
 * 0x00110428: sceCdGetDrive (or status check)
 * 0x001102b8: sceCdSync / sema wait check
 * 0x0010c5c0: sceSifSendCmd / RPC caller (arguments in a0-a3, t0-t3, sp[0])
 * 0x001093c0: SignalSema
 */
extern s32 sceCdNcmdDiskReady(void); /* func_00110428 */
extern s32 sceCd_ncmd_lock_and_bind(s32 arg0); /* func_001102B8 */
extern s32 sceSifCallRpc(void *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, void *arg7, void *arg8); /* func_0010C5C0 */
extern s32 SignalSema(s32 sema); /* func_001093C0 */

/*
 * Globals:
 * 0x001e0000 - 0x3fc8 = 0x001dc038
 * 0x001e0000 - 0x3ffc = 0x001dc004
 * 0x001e0000 - 0x4008 = 0x001dbff8
 * 0x00200000 - 0x5900 = 0x001fa700
 * 0x00110000 - 0x0698 = 0x0010f968
 */
extern s32 D_001DC038;
extern s32 D_001DC004;
extern s32 D_001DBFF8;
extern u8 D_001FA700[];
extern void cd_callback(s32 *arg0); /* func_0010F968 */

/*
 * func_00110EF0 (sceCdStop):
 * Checks drive status, waits/locks synchronization semaphore (command 0xb = 11),
 * sets internal state flags, dispatches SIF RPC command to stop the CD/DVD drive,
 * and rolls back state and signals the semaphore if the dispatch fails.
 */
s32 sceCdStop(void) {
    if (sceCdNcmdDiskReady() != 6) {
        if (sceCd_ncmd_lock_and_bind(11) != 0) {
            D_001DC038 = 6;
            D_001DC004 = 1;

            if (sceSifCallRpc(D_001FA700, 7, 1, 0, 0, 0, 0, (void *)cd_callback, &D_001DC038) >= 0) {
                return 1;
            }

            D_001DC038 = 0;
            D_001DC004 = 0;
            SignalSema(D_001DBFF8);
        }
    }
    return 0;
}
