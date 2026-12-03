/* @orig func_00113760 0x00113760 */
#include "ps2types.h"

/*
 * sceMcGetEntSpace - Memory card get entry space / directory entry space query
 *
 * Checks if a memory card operation is already in progress (D_001DC058 != 0).
 * Validates the card state in D_001FBA80, initializes the request buffer at
 * D_001FBB30 with port, slot, and path string (up to 0x3FF characters),
 * then initiates an async command (0x12) via func_0010C5C0.
 */

extern s32 D_001DC058;
extern u8 D_001FBA80[];
extern u8 D_001FBB30[];
extern u8 D_001FD040[];

extern char *strncpy(u8 *dst, const char *src, s32 maxlen);
extern s32 sceSifCallRpc(void *handle, s32 cmd, s32 subcmd, void *req, s32 req_size, void *resp, s32 resp_size, s32 flags, s32);

s32 sceMcGetEntSpace(s32 port, s32 slot, const char *path) {
    s32 status = D_001DC058;

    if (status == 0) {
        if (*(s32 *)&D_001FBA80[0x24] == 0) {
            return -100;
        }

        *(s32 *)&D_001FBB30[0x00] = port;
        *(s32 *)&D_001FBB30[0x04] = slot;
        strncpy(&D_001FBB30[0x14], path, 0x3ff);
        D_001FBB30[0x413] = 0;

        status = sceSifCallRpc(D_001FBA80, 0x12, 1, D_001FBB30, 0x414, D_001FD040, 4, 0, 0);
        if (status == 0) {
            D_001DC058 = 0x12;
            return 0;
        }
    }

    return status;
}
