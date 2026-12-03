/* @orig func_001A7340 0x001A7340 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern u8 * volatile D_001F28FC;

/**
 * RR_HandleTxf2 - register a 'txf2' texture payload in D_001F28FC's secondary texture table.
 *
 * Called by res_dispatch_chunks for RES_TAG_TXF2. Writes node->data at slot (node->param - 2)
 * starting at D_001F28FC + 0x454 and zeroes the following word.
 * @orig func_001A7340
 */
void RR_HandleTxf2(ResNode *node)
{
    u32 data = node->data;
    s32 offset = ((s32)node->param - 2) * 4;

    *(u32 *)(D_001F28FC + offset + 0x454) = data;
    *(u32 *)(D_001F28FC + offset + 0x458) = 0;
}
