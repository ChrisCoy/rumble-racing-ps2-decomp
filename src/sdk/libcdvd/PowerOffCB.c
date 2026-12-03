/* @orig func_0010FE80 0x0010FE80 */
#include "ps2types.h"

/* Extern declarations for callees */
extern void sceSifInitRpc(void); /* func_0010BD60 */
extern s32 sceSifBindRpc(void *arg0, u32 arg1, s32 arg2); /* func_0010C3F0 */
extern s32 sceSifCallRpc(void *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, void *arg7, void *arg8); /* func_0010C5C0 */
extern void printf(void *arg0); /* func_0011A8C8 */
extern void cd_callback(s32 *arg0); /* func_0010F968 */

/* Extern declarations for globals */
extern s32 D_001DC00C;
extern s32 D_001DBFE8;
extern u8 D_001E6710[];
extern u8 D_001FA4E0[];
extern u32 D_001FA508;

/*
 * func_0010FE80 (PowerOffCB):
 * Checks power off status, handles polling loops with delays,
 * updates power off state, and initiates a shutdown/callback command.
 */
s32 PowerOffCB(void) {
    s32 ret;
    s32 i;
    volatile s32 delay;

    sceSifInitRpc();

    if (D_001DC00C < 0) {
        for (i = 0; i < 18; i++) {
            while (sceSifBindRpc(D_001FA4E0, 0x80000596, 0) < 0) {
                if (D_001DBFE8 > 0) {
                    printf(D_001E6710);
                }
                for (delay = 0x100000; delay != -1; delay--) {
                }
            }

            if (*(s32 *)(D_001FA4E0 + 0x24) != 0) {
                D_001DC00C = 0;
                goto perform_shutdown;
            }

            for (delay = 0x100000; delay != -1; delay--) {
            }
        }
        return 0;
    }

perform_shutdown:
    D_001FA508 = 11;
    ret = sceSifCallRpc(D_001FA4E0, 1, 1, 0, 0, 0, 0, (void *)cd_callback, &D_001FA508);
    return ret > -1;
}
