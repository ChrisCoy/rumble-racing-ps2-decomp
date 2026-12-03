/* @orig func_001A7290 0x001A7290 */
#include "ps2types.h"

typedef struct {
    u8 pad_00[0xFB];
    u8 limg_count;        /* 0xFB */
    u8 pad_FC[0x1C8 - 0xFC];
    u32 limg_list[1];     /* 0x1C8 */
} UiLimgTable;

extern UiLimgTable *D_001F28FC;

/**
 * RR_HandleLimg - append an 'Limg' resource node handle to the frontend state's Limg list.
 *
 * Called by res_dispatch_chunks for RES_TAG_LIMG.
 * @orig func_001A7290
 */
void RR_HandleLimg(u32 limg_node) {
    UiLimgTable *state = D_001F28FC;
    u8 idx = state->limg_count;
    state->limg_count = idx + 1;
    state->limg_list[idx] = limg_node;
}
