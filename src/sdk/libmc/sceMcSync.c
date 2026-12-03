/* @orig func_00112DB0 0x00112DB0 */
#include "ps2types.h"

/* Addresses calculated from MIPS offsets:
 * 0x1e0000 - 0x3fa8 = 0x001DC058 (D_001DC058)
 * 0x200000 - 0x4580 = 0x001FBA80 (D_001FBA80)
 * 0x200000 - 0x2fc0 = 0x001FD040 (D_001FD040)
 */

typedef struct SifRpcClientData SifRpcClientData;

extern s32 D_001DC058;
extern SifRpcClientData D_001FBA80;
extern s32 D_001FD040;

extern s32 sceSifCheckStatRpc(SifRpcClientData *client);

/*
 * func_00112DB0 (sceMcSync)
 *
 * Checks or waits for completion of a memory card RPC operation.
 * If mode (a0) is 0 (blocking), loops until the RPC check returns 0,
 * with a delay loop of 100,000 iterations between polls.
 * Writes status to *cmd (a1) and result to *result (a2) if completed.
 */
s32 sceMcSync(s32 mode, s32 *cmd, s32 *result) {
    s32 ret;

    if (D_001DC058 == 0) {
        return -1;
    }

    ret = sceSifCheckStatRpc(&D_001FBA80);
    if (mode == 0 && ret != 0) {
        do {
            volatile s32 count = 100000;
            while (--count != 0) {
            }
        } while (sceSifCheckStatRpc(&D_001FBA80) != 0);
        ret = 0;
    }

    ret = (ret < 1);

    if (cmd != NULL) {
        *cmd = D_001DC058;
    }

    if (ret != 0) {
        D_001DC058 = 0;
        if (result != NULL) {
            *result = D_001FD040;
        }
    }

    return ret;
}
