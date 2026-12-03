/* @orig func_001CB9C0 0x001CB9C0 */
#include "ps2types.h"

/*
 * Struct representing an entry in the table referenced via $gp - 0x3c50.
 * Entry size is 0x30 (48 bytes), as indicated by param_1 * 3 << 4 = param_1 * 48.
 */
typedef struct Entry {
    u32 unk00;
    u32 value;
    u8 pad[40];
} Entry;

extern Entry D_001EDAA0[]; /* Base pointer resolved from $gp - 0x3c50 */

extern void sceGsSetDefLoadImage(void *buffer, s32 param2, s32 param3, s32 param4, s32 param5, s32 param6, s32 param7, s32 param8);
extern void FlushCache(s32 param1);
extern void sceGsSyncPath(s32 param1);
extern void sceGsExecLoadImage(void *buffer, void *param2);

/*
 * func_001CB9C0:
 * Initializes a local stack buffer using parameters derived from a global table,
 * flushes cache / synchronizes, executes a command via func_001010F0, and synchronizes again.
 */
void gfx_plate_upload_clut(s32 index, void *param2) {
    u8 buffer[96] __attribute__((aligned(16)));
    Entry *D_GP_3C50 = *(Entry **)(ps2_gp - 0x3C50);
    
    s16 val = (s16)(D_GP_3C50[index].value & 0xfffcffff);

    sceGsSetDefLoadImage(buffer, val, 1, 0, 0, 0, 8, 2);
    FlushCache(0);
    sceGsSyncPath(0);
    sceGsExecLoadImage(buffer, param2);
    sceGsSyncPath(0);
}
