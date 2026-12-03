/* @orig func_00112B98 0x00112B98 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void sceSifWriteBackDCache(void *ptr, s32 size); /* func_0010BCB0 */
extern s32 sceSifCallRpc(void *p0, s32 p1, s32 p2, void *p3, s32 p4, void *p5, s32 p6, void *p7, void *p8); /* func_0010C5C0 */

/*
 * Global variables referenced by address:
 *   0x001dc058: status / state flag (-0x3fa8 from 0x001e0000)
 *   0x001fba80: context / channel struct (-0x4580 from 0x00200000), offset 0x24 is checked
 *   0x001fbb00: request packet buffer (-0x4500 from 0x00200000)
 *   0x001fbf80: buffer / work area (-0x4080 from 0x00200000)
 *   0x001fd040: table / buffer (-0x2fc0 from 0x00200000)
 *   0x00112b08: callback / function pointer (0x2b08 from 0x00110000)
 */
extern s32 D_001DC058;
extern u8 D_001FBA80[];
extern u8 D_001FBB00[];
extern u8 D_001FBF80[];
extern u8 D_001FD040[];
extern void mceIntrReadFixAlign(void *p); /* func_00112B08 */

/**
 * func_00112B98 - sceMcRead implementation
 *
 * Checks if the Memory Card system is idle and initialized. If so, prepares
 * a read request packet with the given parameters and dispatches it via func_0010C5C0.
 */
s32 sceMcRead(s32 fd, void *buffer, s32 size)
{
    s32 status = D_001DC058;

    if (status != 0) {
        return status;
    }

    if (*(s32 *)(D_001FBA80 + 0x24) == 0) {
        return -100;
    }

    *(s32 *)(D_001FBB00 + 0x00) = fd;
    *(void **)(D_001FBB00 + 0x18) = buffer;
    *(s32 *)(D_001FBB00 + 0x0C) = size;
    *(void **)(D_001FBB00 + 0x1C) = D_001FBF80;

    sceSifWriteBackDCache(buffer, size);
    sceSifWriteBackDCache(D_001FBF80, 0xC0);

    status = sceSifCallRpc(D_001FBA80, 5, 1, D_001FBB00, 0x30, D_001FD040, 4, (void *)mceIntrReadFixAlign, D_001FBF80);
    if (status == 0) {
        D_001DC058 = 5;
    }

    return status;
}
