/* @orig func_001A7330 0x001A7330 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern u8 *D_001F28FC;

/**
 * RR_HandleMclc - store the 'McIc' (memory-card icon) payload pointer in D_001F28FC + 0x440.
 *
 * Called by res_dispatch_chunks for RES_TAG_MCIC.
 * @orig func_001A7330
 */
void RR_HandleMclc(ResNode *node) {
    *(u32 *)(D_001F28FC + 0x440) = node->data;
}
