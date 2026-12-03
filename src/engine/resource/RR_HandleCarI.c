/* @orig func_001A7310 0x001A7310 */
#include "ps2types.h"

typedef struct {
    u8 pad_00[0xFE];
    u8 cari_count;        /* 0xFE */
    u8 pad_FF[0x25C - 0xFF];
    u32 cari_list[1];     /* 0x25C */
} UiCarImgTable;

extern UiCarImgTable *D_001F28FC;

/**
 * RR_HandleCarI - append a 'CarI' (car image) resource node handle to the frontend state's list.
 *
 * Called by res_dispatch_chunks for RES_TAG_CARI.
 * @orig func_001A7310
 */
void RR_HandleCarI(u32 cari_node) {
    UiCarImgTable *state = D_001F28FC;
    u8 idx = state->cari_count;
    state->cari_count = idx + 1;
    state->cari_list[idx] = cari_node;
}
