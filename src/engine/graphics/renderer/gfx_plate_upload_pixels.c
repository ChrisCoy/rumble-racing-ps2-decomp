/* @orig func_001CBA60 0x001CBA60 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void sceGsSetDefLoadImage(void *sp_buf, s16 param_2, s16 param_3, s16 param_4, s32 param_5, s32 param_6, s32 param_7, s32 param_8);
extern void FlushCache(s32 mode);
extern s32 sceGsSyncPath(s32 mode);
extern void sceGsExecLoadImage(void *sp_buf, void *data);

/*
 * Struct representing an entry in the table indexed by param_1.
 * Stride is 0x30 bytes:
 *   v0 = (param_1 << 1) + param_1 = param_1 * 3
 *   a1 = v0 << 4 = param_1 * 48 = param_1 * 0x30
 */
struct Entry_001CBA60 {
    s32 val0;       /* 0x00 */
    u32 unk04;      /* 0x04 */
    s16 val2;       /* 0x08 */
    s16 unk0a;      /* 0x0a */
    s16 val1;       /* 0x0c */
    s16 unk0e;      /* 0x0e */
    u8  pad[0x20];  /* 0x10..0x2f */
};

/* Base table pointer referenced at -0x3c50($gp) */
#define D_001CBA60_GP (*(struct Entry_001CBA60 **)(ps2_gp - 0x3C50))

/*
 * func_001CBA60
 *
 * Sets up a buffer on the stack, initializes it with data from the table
 * entry corresponding to index param_1, flushes the cache, and performs
 * setup/processing callbacks.
 */
void gfx_plate_upload_pixels(s32 index, void *data) {
    u8 buffer[0x60] __attribute__((aligned(16)));
    struct Entry_001CBA60 *entry = &D_001CBA60_GP[index];

    /*
     * The bitmask and double shift isolate/sign-extend:
     *   and    v0, v1, 0xfffcffff
     *   dsll32 a1, v0, 16
     *   dsra32 a1, a1, 16
     * passing the masked 16-bit field as signed short.
     */
    s16 arg1 = (s16)(entry->val0 & 0xfffcffff);
    s16 arg2 = entry->val1;
    s16 arg3 = entry->val2;

    sceGsSetDefLoadImage(buffer, arg1, arg2, arg3, 0, 0, 0x80, 0x20);
    FlushCache(0);
    sceGsSyncPath(0);
    sceGsExecLoadImage(buffer, data);
    sceGsSyncPath(0);
}
