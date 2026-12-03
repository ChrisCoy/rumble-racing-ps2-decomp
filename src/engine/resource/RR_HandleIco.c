/* @orig func_001A7560 0x001A7560 */
#include "ps2types.h"
#include "engine/resource/res.h"

typedef struct {
    u8 pad_000[0x97C];
    u32 ico_data[3];      /* 0x97C */
    u32 ico_size[1];      /* 0x988 */
} UiIcoTable;

extern UiIcoTable *D_001F28FC;

/**
 * RR_HandleIco - register an 'ico ' resource's data pointer and byte size in D_001F28FC.
 *
 * Called by res_dispatch_chunks for RES_TAG_ICO. Indexed by node->param.
 * @orig func_001A7560
 */
void RR_HandleIco(ResNode *node) {
    D_001F28FC->ico_data[(s32)node->param] = node->data;
    D_001F28FC->ico_size[(s32)node->param] = node->param2;
}
