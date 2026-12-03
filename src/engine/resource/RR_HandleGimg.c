/* @orig func_001A72F0 0x001A72F0 */
#include "ps2types.h"

typedef struct {
    u8 pad_00[0xFF];
    u8 gimg_count;        /* 0xFF */
    u8 pad_100[0x30C];
    u32 gimg_list[1];     /* 0x40C */
} UiGimgTable;

extern UiGimgTable *D_001F28FC;

/**
 * RR_HandleGimg - append a 'Gimg' resource node handle to the frontend state's Gimg list.
 *
 * Called by res_dispatch_chunks for RES_TAG_GIMG.
 * @orig func_001A72F0
 */
void RR_HandleGimg(u32 gimg_node) {
    UiGimgTable *state = D_001F28FC;
    u8 idx = state->gimg_count;
    state->gimg_count = idx + 1;
    state->gimg_list[idx] = gimg_node;
}
