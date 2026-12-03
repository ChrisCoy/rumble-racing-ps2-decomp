/* @orig func_001A72B0 0x001A72B0 */
#include "ps2types.h"

typedef struct {
    u8 pad_00[0xFC];
    u8 timg_count;        /* 0xFC */
    u8 pad_FD[0x1E8 - 0xFD];
    u32 timg_list[1];     /* 0x1E8 */
} UiTimgTable;

extern UiTimgTable *D_001F28FC;

/**
 * RR_HandleTimg - append a 'Timg' resource node handle to the frontend state's Timg list.
 *
 * Called by res_dispatch_chunks for RES_TAG_TIMG.
 * @orig func_001A72B0
 */
void RR_HandleTimg(u32 timg_node) {
    UiTimgTable *state = D_001F28FC;
    u8 idx = state->timg_count;
    state->timg_count = idx + 1;
    state->timg_list[idx] = timg_node;
}
