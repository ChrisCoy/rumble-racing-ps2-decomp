#include "ps2types.h"

extern u8 *D_001F28FC; /* frontend state manager (gp+0x120c) */
extern u8 D_001F30D0;  /* active preview streaming slot (gp+0x19e0) */
extern u8 D_001F2B2E;  /* preview stream busy flag (gp+0x143e) */

/*
 * frontend_preview_begin_o3d (@orig func_001A6EB0)
 *
 * Clears the pending-O3D flag (+0x72F) across all 3 frontend car preview
 * slots; if on a car-select screen and the active streaming slot is ready,
 * marks its +0x72F flag and returns its index (otherwise clears busy & -1).
 */
s32 frontend_preview_begin_o3d(void)
{
    s32 i;
    u8 *base;
    s16 screen_id;
    u32 idx;

    for (i = 0; i < 2; i += 2) {
        base = D_001F28FC;
        *(u8 *)(base + i * 0x14 + 0x72f) = 0;
        *(u8 *)(base + i * 0x14 + 0x743) = 0;
    }
    for (; i < 3; i++) {
        base = D_001F28FC;
        *(u8 *)(base + i * 0x14 + 0x72f) = 0;
    }

    base = D_001F28FC;
    screen_id = *(s16 *)base;

    if (screen_id == 0x4b0 || screen_id == 0x6a4 || screen_id == 0x708) {
        idx = (u32)D_001F30D0;
        if (*(u8 *)(base + idx * 0x14 + 0x730) == 2 &&
            *(u8 *)(base + idx * 0x14 + 0x72e) == 0) {
            *(u8 *)(base + idx * 0x14 + 0x72f) = 1;
            return D_001F30D0;
        }
    }

    D_001F2B2E = 0;
    return -1;
}
