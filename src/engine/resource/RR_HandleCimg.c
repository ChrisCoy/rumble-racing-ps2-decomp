/* @orig func_001A72D0 0x001A72D0 */
#include "ps2types.h"

typedef struct {
    u8 pad_00[0xFD];
    u8 cimg_count;        /* 0xFD */
    u8 pad_FE[0x228 - 0xFE];
    u32 cimg_list[1];     /* 0x228 */
} UiCimgTable;

extern UiCimgTable *D_001F28FC;

/**
 * RR_HandleCimg - append a 'Cimg' resource node handle to the frontend state's Cimg list.
 *
 * Called by res_dispatch_chunks for RES_TAG_CIMG.
 * @orig func_001A72D0
 */
void RR_HandleCimg(u32 cimg_node) {
    UiCimgTable *state = D_001F28FC;
    u8 idx = state->cimg_count;
    state->cimg_count = idx + 1;
    state->cimg_list[idx] = cimg_node;
}
