/* @orig func_001A7250 0x001A7250 */
#include "ps2types.h"

typedef struct {
    u8 pad_00[0xFA];
    u8 bimg_count;        /* 0xFA */
    u8 pad_FB[0x100 - 0xFB];
    u32 bimg_list[1];     /* 0x100 */
} UiBimgTable;

extern UiBimgTable *D_001F28FC;

/**
 * RR_HandleBimg - append a 'Bimg' resource node handle to the frontend state's Bimg list.
 *
 * Called by res_dispatch_chunks for RES_TAG_BIMG.
 * @param bimg_node  ResNode pointer (as u32) for the loaded Bimg chunk.
 * @orig func_001A7250
 */
void RR_HandleBimg(u32 bimg_node) {
    UiBimgTable *state = D_001F28FC;
    u8 idx = state->bimg_count;
    state->bimg_count = idx + 1;
    state->bimg_list[idx] = bimg_node;
}
