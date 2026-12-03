/* @orig func_0010CD48 0x0010CD48 */
#include "ps2types.h"

/* Extern callees */
extern void sceSifInitRpc(void); /* func_0010BD60 */
extern s32 sceSifBindRpc(void *arg0, u32 arg1, s32 arg2); /* func_0010C3F0 */
extern s32 sceSifWriteBackDCache(void *arg0, s32 arg1); /* func_0010BCB0 */
extern s32 sceSifCallRpc(void *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, void *arg5, s32 arg6, s32 arg7, s32); /* func_0010C5C0 */

/* Extern data */
extern u8 D_001F9D10[];
extern u8 D_001F9C10[];
extern u8 D_001F9B80[];
extern u8 D_001F9B40[];
extern u32 D_001F9D38;
extern s32 D_001DBF7C;

/**
 * sceFsInit
 * Initializes filesystem interface, waits for hardware/media ready,
 * clears descriptor table entries, initializes buffer, and reads volume info.
 */
s32 sceFsInit(void) {
    s32 i;
    u8 *entry;
    s32 status;
    u32 val;

    sceSifInitRpc();

    while (1) {
        if (sceSifBindRpc(D_001F9D10, 0x80000001, 0) < 0) {
            return -1;
        }

        if (*(volatile s32 *)(D_001F9D10 + 0x24) != 0) {
            break;
        }

        /* Delay / busy-wait loop */
        for (i = 0x100000 - 1; i != -1; i--) {
            /* busy wait */
        }
    }

    /* Clear field at offset 4 of 16-byte records */
    for (entry = D_001F9C10; entry < D_001F9C10 + 0x100; entry += 0x10) {
        *(u32 *)(entry + 4) = 0;
    }

    sceSifWriteBackDCache(D_001F9B80, 0x40);

    status = sceSifCallRpc(D_001F9D10, 0xff, 0, 0, 0, D_001F9B40, 4, 0, 0);
    if (status < 0) {
        return (s32)0xfffeffff;
    }

    /* Unaligned copy of 4 bytes from uncached mirror (0x20000000 | addr) */
    __builtin_memcpy(&val, (void *)((u32)D_001F9B40 | 0x20000000), sizeof(val));
    __builtin_memcpy(&D_001F9D38, &val, sizeof(val));

    D_001DBF7C = 1;
    return 0;
}
