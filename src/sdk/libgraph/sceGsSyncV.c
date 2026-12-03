/* @orig func_00100A18 0x00100A18 */
#include "ps2types.h"

/* Forward declarations */
typedef struct GsSyncData {
    s16 mode;       /* +0x0: lh 0($s0) */
    s16 pad0;
    s32 field_4;
    s32 is_async;   /* +0x8: lw 8($s0) (was wrongly at +0x4) */
} GsSyncData;

extern GsSyncData *gs_get_graph_state(void);
extern void VSync(void);
extern s64 VSync2(void);

#define GS_CSR ((volatile u64 *)0x12001000)

/**
 * sceGsSyncV - Synchronize with vertical blanking interval.
 * Checks sync mode and status, returning the vertical field/sync flag (bit 13).
 */
s32 sceGsSyncV(void) {
    GsSyncData *syncData = gs_get_graph_state();
    s32 result = 1;

    if (syncData->is_async == 0) {
        VSync();
        if (syncData->mode == 1) {
            result = (s32)((ps2_ld64(0x12001000) >> 13) & 1);
        }
    } else {
        s64 csr = VSync2();
        if (syncData->mode == 1) {
            result = (s32)((csr >> 13) & 1);
        }
    }

    return result;
}
