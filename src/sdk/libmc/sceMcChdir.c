/* @orig func_00113198 0x00113198 */
#include "ps2types.h"

/*
 * sceMcChdir
 * Changes the current directory on a memory card.
 *
 * Checks if a memory card operation is already in progress (D_001DC058 != 0),
 * or if the subsystem is uninitialized (D_001FBAA4 == 0, returns -100 / -0x64).
 * Copies the new path string, zeroes the output buffer, dispatches an RPC
 * command (command 0x0C) to the IOP, and marks D_001DC058 with the active command.
 */

extern s32 D_001DC058;
extern s32 D_001FBAA4;
extern u8 D_001FBA80[];
extern u8 D_001FBB30[];
extern u8 D_001FC040[];
extern u8 D_001FD040[];
extern void mceStorePwd(char *dest); /* func_00113110 */

extern void strncpy(u8 *dst, const char *src, u32 max_len); /* func_0011B190 */
extern void sceSifWriteBackDCache(void *buf, u32 size); /* func_0010BCB0 */
extern s32 sceSifCallRpc(void *client, s32 cmd, s32 mode, void *send_buf, s32 send_size, void *recv_buf, s32 recv_size, void *cb, s32 cb_arg); /* func_0010C5C0 */

s32 sceMcChdir(s32 port, s32 slot, const char *path, s32 flag) {
    s32 ret;

    ret = D_001DC058;
    if (ret == 0) {
        if (D_001FBAA4 == 0) {
            return -100;
        }

        *(s32 *)&D_001FBB30[0] = port;
        *(s32 *)&D_001FBB30[4] = slot;
        *(void **)&D_001FBB30[0x10] = D_001FC040;

        strncpy(&D_001FBB30[0x14], path, 0x3FF);
        D_001FBB30[0x413] = 0;

        sceSifWriteBackDCache(D_001FC040, 0x400);

        ret = sceSifCallRpc(
            D_001FBA80,
            0xC,
            1,
            D_001FBB30,
            0x414,
            D_001FD040,
            4,
            (void *)mceStorePwd,
            flag
        );

        if (ret == 0) {
            D_001DC058 = 0xC;
        }
    }

    return ret;
}
