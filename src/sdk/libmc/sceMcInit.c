/* @orig func_00112630 0x00112630 */
#include "ps2types.h"

/*
 * sceMcInit (func_00112630)
 * Initializes the Memory Card library interface, waiting for the
 * SIF / IOP RPC service to become ready, and queries module/library versions.
 */

extern void sceSifInitRpc(void); /* func_0010BD60 */
extern s32 sceSifBindRpc(void *, u32, s32); /* func_0010C3F0 */
extern s32 sceSifCallRpc(void *, s32, s32, void *, s32, void *, s32, s32, s32); /* func_0010C5C0 */
extern void printf(const char *); /* func_0011A8C8 */

extern u8 D_001FBA80[];
extern u8 D_001FBB00[];
extern s32 D_001FD040[];

s32 sceMcInit(void) {
    s32 res;
    volatile s32 count;

    sceSifInitRpc();

    while (1) {
        res = sceSifBindRpc(D_001FBA80, 0x80000400, 0);
        if (res < 0) {
            printf((const char *)0x001E6B00);
            while (1) {
            }
        }

        if (*(s32 *)&D_001FBA80[0x24] != 0) {
            break;
        }

        count = 0x100000;
        do {
            count--;
        } while (count != 0);
    }

    res = sceSifCallRpc(D_001FBA80, 0xFE, 0, D_001FBB00, 0x30, D_001FD040, 0xC, 0, 0);
    if (res < 0) {
        *(s32 *)&D_001FBA80[0x24] = 0;
        return res - 100;
    }

    if (D_001FD040[1] < 0x20A) {
        printf((const char *)0x001E6B18);
        *(s32 *)&D_001FBA80[0x24] = 0;
        return -0x78;
    }

    if (D_001FD040[2] < 0x20E) {
        printf((const char *)0x001E6B40);
        *(s32 *)&D_001FBA80[0x24] = 0;
        return -0x79;
    }

    return D_001FD040[0];
}
