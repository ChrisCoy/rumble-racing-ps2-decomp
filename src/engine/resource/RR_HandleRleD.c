/* @orig func_001A7370 0x001A7370 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern void res_list_append(ResNode *node); /* func_00127B10 */
extern u8 *D_001F28FC;

/**
 * RR_HandleRleD - keep an 'RleD' resource node and fix up its two internal table pointers.
 *
 * Called by res_dispatch_chunks for RES_TAG_RLED. Appends the node to the kept-resource list,
 * registers node->data at D_001F28FC + 0xA04, and fills payload offsets +4 and +8 from the
 * 16-bit entry count at +0 and shift count at +2.
 * @orig func_001A7370
 */
void RR_HandleRleD(ResNode *node)
{
    u8 *data;
    u32 stride;
    u8 shift;
    u16 count;
    u8 *table1;

    res_list_append(node);
    data = (u8 *)node->data;
    *(u8 **)(D_001F28FC + 0x0A04) = data;

    shift = data[2];
    count = *(u16 *)data;
    stride = (1 << shift);

    table1 = data + (((u32)count * stride) << 1) + 12;
    *(u8 **)(data + 4) = table1;

    count = *(u16 *)data;
    table1 = *(u8 **)(data + 4);
    *(u8 **)(data + 8) = table1 + ((u32)count * 4);
}
